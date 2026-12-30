#include "fighter_sprite_atlas_x11.hpp"

#include <png.h>
#include <X11/Xutil.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace potreby {
namespace {

unsigned long packChannel(unsigned char value, unsigned long mask) noexcept
{
    if (mask == 0) return 0;
    const unsigned shift = std::countr_zero(mask);
    const unsigned long maximum = mask >> shift;
    const unsigned long scaled =
        (static_cast<unsigned long>(value) * maximum + 127UL) / 255UL;
    return (scaled << shift) & mask;
}

unsigned char unpackChannel(unsigned long pixel, unsigned long mask) noexcept
{
    if (mask == 0) return 0;
    const unsigned shift = std::countr_zero(mask);
    const unsigned long maximum = mask >> shift;
    if (maximum == 0) return 0;
    const unsigned long value = (pixel & mask) >> shift;
    return static_cast<unsigned char>((value * 255UL + maximum / 2UL) / maximum);
}

bool validFrame(const SpriteFrame& frame, unsigned int atlas_width,
                unsigned int atlas_height) noexcept
{
    if (frame.x < 0 || frame.y < 0 || frame.width <= 0 || frame.height <= 0)
        return false;
    const auto right = static_cast<unsigned long long>(frame.x) +
                       static_cast<unsigned long long>(frame.width);
    const auto bottom = static_cast<unsigned long long>(frame.y) +
                        static_cast<unsigned long long>(frame.height);
    return right <= atlas_width && bottom <= atlas_height;
}

void releasePage(Display* display,
                 FighterSpriteAtlasX11::AtlasPage& page) noexcept
{
    if (display && page.alpha_mask != 0) XFreePixmap(display, page.alpha_mask);
    if (page.image) XDestroyImage(page.image);
    page = {};
}

} // namespace

std::size_t FighterSpriteAtlasX11::ScaledKeyHash::operator()(
    const ScaledKey& key) const noexcept
{
    std::size_t value = 0xcbf29ce484222325ULL;
    const auto mix = [&value](std::uint64_t part) {
        value ^= static_cast<std::size_t>(part);
        value *= static_cast<std::size_t>(0x100000001b3ULL);
    };
    mix(key.atlas_page);
    mix(static_cast<std::uint32_t>(key.x));
    mix(static_cast<std::uint32_t>(key.y));
    mix(static_cast<std::uint32_t>(key.width));
    mix(static_cast<std::uint32_t>(key.height));
    mix(static_cast<std::uint32_t>(key.destination_width));
    mix(static_cast<std::uint32_t>(key.destination_height));
    mix(key.flip_horizontal ? 1U : 0U);
    return value;
}

FighterSpriteAtlasX11::~FighterSpriteAtlasX11()
{
    reset();
}

bool FighterSpriteAtlasX11::load(Display* display, int screen,
                                 const std::filesystem::path& path,
                                 std::string* error)
{
    return loadPages(display, screen, std::vector<std::filesystem::path>{path}, error);
}

bool FighterSpriteAtlasX11::loadPages(
    Display* display, int screen,
    const std::vector<std::filesystem::path>& paths,
    std::string* error)
{
    reset();
    const auto fail = [error](const std::string& message) {
        if (error) *error = message;
        return false;
    };
    if (!display) return fail("X11 display is null");
    if (paths.empty()) return fail("sprite atlas page list is empty");
    if (paths.size() > 256U) return fail("sprite atlas page count exceeds 256");

    display_ = display;
    screen_ = screen;
    page_paths_ = paths;
    pages_.resize(paths.size());

    if (!loadPage(0, error)) {
        reset();
        return false;
    }
    if (error) error->clear();
    return true;
}

bool FighterSpriteAtlasX11::loadPage(std::size_t index,
                                     std::string* error) const
{
    const auto fail = [error](const std::string& message) {
        if (error) *error = message;
        return false;
    };
    if (!display_ || index >= page_paths_.size() || index >= pages_.size())
        return fail("sprite atlas page index is outside the page list");

    const auto& path = page_paths_[index];
    if (pages_[index].image && pages_[index].alpha_mask != 0) return true;

    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    const std::string filename = path.string();
    if (!png_image_begin_read_from_file(&png, filename.c_str()))
        return fail("cannot open sprite atlas page: " + filename);

    const unsigned int png_width = png.width;
    const unsigned int png_height = png.height;
    if (png_width == 0 || png_height == 0 ||
        png_width > 32768U || png_height > 32768U) {
        png_image_free(&png);
        return fail("sprite atlas page dimensions are invalid or exceed 32768px");
    }

    png.format = PNG_FORMAT_RGBA;
    std::vector<png_byte> rgba(PNG_IMAGE_SIZE(png));
    if (!png_image_finish_read(&png, nullptr, rgba.data(), 0, nullptr)) {
        png_image_free(&png);
        return fail("cannot decode sprite atlas page PNG: " + filename);
    }

    Visual* visual = DefaultVisual(display_, screen_);
    const unsigned int depth =
        static_cast<unsigned int>(DefaultDepth(display_, screen_));
    XImage* image = XCreateImage(
        display_, visual, depth, ZPixmap, 0, nullptr,
        png_width, png_height, 32, 0);
    if (!image) {
        png_image_free(&png);
        return fail("XCreateImage failed for sprite atlas page");
    }

    const auto bytes = static_cast<std::size_t>(image->bytes_per_line) *
                       static_cast<std::size_t>(image->height);
    image->data = static_cast<char*>(std::calloc(bytes, 1));
    if (!image->data) {
        image->data = nullptr;
        XDestroyImage(image);
        png_image_free(&png);
        return fail("out of memory allocating X11 sprite page pixels");
    }

    const int bitmap_stride = (static_cast<int>(png_width) + 7) / 8;
    std::vector<char> mask_bits(
        static_cast<std::size_t>(bitmap_stride) * png_height, 0);
    std::vector<unsigned char> alpha_values(
        static_cast<std::size_t>(png_width) * png_height, 0);

    for (unsigned int y = 0; y < png_height; ++y) {
        for (unsigned int x = 0; x < png_width; ++x) {
            const std::size_t offset =
                (static_cast<std::size_t>(y) * png_width + x) * 4U;
            const unsigned char red = rgba[offset];
            const unsigned char green = rgba[offset + 1U];
            const unsigned char blue = rgba[offset + 2U];
            const unsigned char alpha = rgba[offset + 3U];
            const unsigned long pixel =
                packChannel(red, visual->red_mask) |
                packChannel(green, visual->green_mask) |
                packChannel(blue, visual->blue_mask);
            XPutPixel(image, static_cast<int>(x), static_cast<int>(y), pixel);
            alpha_values[static_cast<std::size_t>(y) * png_width + x] = alpha;
            if (alpha >= 128U) {
                const std::size_t mask_offset =
                    static_cast<std::size_t>(y) *
                    static_cast<std::size_t>(bitmap_stride) + x / 8U;
                mask_bits[mask_offset] = static_cast<char>(
                    static_cast<unsigned char>(mask_bits[mask_offset]) |
                    static_cast<unsigned char>(1U << (x & 7U)));
            }
        }
    }

    const Pixmap mask = XCreateBitmapFromData(
        display_, RootWindow(display_, screen_), mask_bits.data(),
        png_width, png_height);
    png_image_free(&png);
    if (mask == 0) {
        XDestroyImage(image);
        return fail("XCreateBitmapFromData failed for sprite alpha mask");
    }

    pages_[index] = AtlasPage{
        image, mask, png_width, png_height, std::move(alpha_values)};
    if (error) error->clear();
    return true;
}

const FighterSpriteAtlasX11::AtlasPage* FighterSpriteAtlasX11::pageFor(
    const SpriteFrame& frame) const noexcept
{
    const std::size_t index = frame.atlas_page;
    if (!display_ || index >= page_paths_.size() || index >= pages_.size())
        return nullptr;
    if (!pages_[index].image || pages_[index].alpha_mask == 0) {
        if (!loadPage(index, nullptr)) return nullptr;
    }
    const AtlasPage& page = pages_[index];
    return page.image && page.alpha_mask != 0 &&
           validFrame(frame, page.width, page.height)
        ? &page : nullptr;
}

void FighterSpriteAtlasX11::reset() noexcept
{
    if (display_) {
        for (auto& entry : scaled_frames_) {
            if (entry.second.alpha_mask != 0)
                XFreePixmap(display_, entry.second.alpha_mask);
            if (entry.second.image) XDestroyImage(entry.second.image);
        }
        for (auto& page : pages_) releasePage(display_, page);
    } else {
        for (auto& entry : scaled_frames_) {
            if (entry.second.image) XDestroyImage(entry.second.image);
        }
    }
    scaled_frames_.clear();
    pages_.clear();
    page_paths_.clear();
    display_ = nullptr;
    screen_ = 0;
}

bool FighterSpriteAtlasX11::loaded() const noexcept
{
    return display_ != nullptr && !pages_.empty() &&
           pages_[0].image != nullptr && pages_[0].alpha_mask != 0;
}

bool FighterSpriteAtlasX11::pageLoaded(std::uint16_t page) const noexcept
{
    const std::size_t index = page;
    return index < pages_.size() && pages_[index].image != nullptr &&
           pages_[index].alpha_mask != 0;
}

bool FighterSpriteAtlasX11::draw(
    Drawable target, GC graphics_context, const SpriteFrame& frame,
    int center_x, int baseline_y) const noexcept
{
    const AtlasPage* page = pageFor(frame);
    if (!page || !graphics_context) return false;

    const int destination_x = center_x - frame.width / 2;
    const int destination_y = baseline_y - frame.height;
    XSetClipMask(display_, graphics_context, page->alpha_mask);
    XSetClipOrigin(display_, graphics_context,
                   destination_x - frame.x, destination_y - frame.y);
    XPutImage(display_, target, graphics_context, page->image,
              frame.x, frame.y, destination_x, destination_y,
              static_cast<unsigned int>(frame.width),
              static_cast<unsigned int>(frame.height));
    XSetClipMask(display_, graphics_context, None);
    XSetClipOrigin(display_, graphics_context, 0, 0);
    return true;
}

const FighterSpriteAtlasX11::ScaledFrame*
FighterSpriteAtlasX11::getScaledFrame(
    const SpriteFrame& frame, int destination_width,
    int destination_height, bool flip_horizontal) const noexcept
{
    const AtlasPage* page = pageFor(frame);
    if (!page || destination_width <= 0 || destination_height <= 0 ||
        destination_width > 2048 || destination_height > 2048)
        return nullptr;

    const ScaledKey key{
        frame.atlas_page, frame.x, frame.y, frame.width, frame.height,
        destination_width, destination_height, flip_horizontal};
    const auto found = scaled_frames_.find(key);
    if (found != scaled_frames_.end()) return &found->second;

    XImage* scaled_image = XCreateImage(
        display_, DefaultVisual(display_, screen_),
        static_cast<unsigned int>(DefaultDepth(display_, screen_)),
        ZPixmap, 0, nullptr,
        static_cast<unsigned int>(destination_width),
        static_cast<unsigned int>(destination_height), 32, 0);
    if (!scaled_image) return nullptr;

    const auto bytes = static_cast<std::size_t>(scaled_image->bytes_per_line) *
                       static_cast<std::size_t>(scaled_image->height);
    scaled_image->data = static_cast<char*>(std::calloc(bytes, 1));
    if (!scaled_image->data) {
        scaled_image->data = nullptr;
        XDestroyImage(scaled_image);
        return nullptr;
    }

    const int bitmap_stride = (destination_width + 7) / 8;
    std::vector<char> mask_bits(
        static_cast<std::size_t>(bitmap_stride) *
        static_cast<std::size_t>(destination_height), 0);

    for (int y = 0; y < destination_height; ++y) {
        const int source_y = frame.y + (y * frame.height) / destination_height;
        for (int x = 0; x < destination_width; ++x) {
            const int scaled_x = flip_horizontal ? destination_width - 1 - x : x;
            const int source_x = frame.x +
                (scaled_x * frame.width) / destination_width;
            XPutPixel(scaled_image, x, y,
                      XGetPixel(page->image, source_x, source_y));
            const auto alpha_index =
                static_cast<std::size_t>(source_y) * page->width +
                static_cast<std::size_t>(source_x);
            if (alpha_index < page->alpha.size() &&
                page->alpha[alpha_index] >= 128U) {
                const std::size_t mask_offset =
                    static_cast<std::size_t>(y) *
                    static_cast<std::size_t>(bitmap_stride) +
                    static_cast<std::size_t>(x / 8);
                mask_bits[mask_offset] = static_cast<char>(
                    static_cast<unsigned char>(mask_bits[mask_offset]) |
                    static_cast<unsigned char>(
                        1U << (static_cast<unsigned int>(x) & 7U)));
            }
        }
    }

    const Pixmap scaled_mask = XCreateBitmapFromData(
        display_, RootWindow(display_, screen_), mask_bits.data(),
        static_cast<unsigned int>(destination_width),
        static_cast<unsigned int>(destination_height));
    if (scaled_mask == 0) {
        XDestroyImage(scaled_image);
        return nullptr;
    }

    const auto [position, inserted] = scaled_frames_.emplace(
        key, ScaledFrame{scaled_image, scaled_mask});
    if (!inserted) {
        XFreePixmap(display_, scaled_mask);
        XDestroyImage(scaled_image);
    }
    return &position->second;
}

bool FighterSpriteAtlasX11::drawBlended(
    Drawable target, GC graphics_context, const SpriteFrame& from,
    const SpriteFrame& to, int center_x, int baseline_y,
    int destination_width, int destination_height,
    float progress, bool flip_horizontal) const noexcept
{
    if (!graphics_context) return false;
    const AtlasPage* from_page = pageFor(from);
    const AtlasPage* to_page = pageFor(to);
    if (!from_page || !to_page) return false;

    const float weight = std::clamp(progress, 0.0f, 1.0f);
    if (weight <= 0.0f)
        return drawScaled(target, graphics_context, from, center_x, baseline_y,
                          destination_width, destination_height, flip_horizontal);
    if (weight >= 1.0f)
        return drawScaled(target, graphics_context, to, center_x, baseline_y,
                          destination_width, destination_height, flip_horizontal);

    const ScaledFrame* old_frame = getScaledFrame(
        from, destination_width, destination_height, flip_horizontal);
    const ScaledFrame* new_frame = getScaledFrame(
        to, destination_width, destination_height, flip_horizontal);
    if (!old_frame || !new_frame || !old_frame->image || !new_frame->image)
        return false;

    const int destination_x = center_x - destination_width / 2;
    const int destination_y = baseline_y - destination_height;
    XImage* background = XGetImage(
        display_, target, destination_x, destination_y,
        static_cast<unsigned int>(destination_width),
        static_cast<unsigned int>(destination_height), AllPlanes, ZPixmap);
    if (!background) {
        return drawScaled(target, graphics_context,
            weight < 0.5f ? from : to, center_x, baseline_y,
            destination_width, destination_height, flip_horizontal);
    }

    XImage* blended = XCreateImage(
        display_, DefaultVisual(display_, screen_),
        static_cast<unsigned int>(DefaultDepth(display_, screen_)),
        ZPixmap, 0, nullptr,
        static_cast<unsigned int>(destination_width),
        static_cast<unsigned int>(destination_height), 32, 0);
    if (!blended) {
        XDestroyImage(background);
        return drawScaled(target, graphics_context,
            weight < 0.5f ? from : to, center_x, baseline_y,
            destination_width, destination_height, flip_horizontal);
    }

    const auto bytes = static_cast<std::size_t>(blended->bytes_per_line) *
                       static_cast<std::size_t>(blended->height);
    blended->data = static_cast<char*>(std::calloc(bytes, 1));
    if (!blended->data) {
        blended->data = nullptr;
        XDestroyImage(blended);
        XDestroyImage(background);
        return false;
    }

    Visual* visual = DefaultVisual(display_, screen_);
    const unsigned long red_mask = visual->red_mask;
    const unsigned long green_mask = visual->green_mask;
    const unsigned long blue_mask = visual->blue_mask;
    for (int y = 0; y < destination_height; ++y) {
        const int from_y = from.y + (y * from.height / destination_height);
        const int to_y = to.y + (y * to.height / destination_height);
        for (int x = 0; x < destination_width; ++x) {
            const int scaled_x = flip_horizontal ? destination_width - 1 - x : x;
            const int from_x = from.x + scaled_x * from.width / destination_width;
            const int to_x = to.x + scaled_x * to.width / destination_width;
            const std::size_t from_alpha_index =
                static_cast<std::size_t>(from_y) * from_page->width +
                static_cast<std::size_t>(from_x);
            const std::size_t to_alpha_index =
                static_cast<std::size_t>(to_y) * to_page->width +
                static_cast<std::size_t>(to_x);
            const double from_alpha = from_alpha_index < from_page->alpha.size()
                ? (static_cast<double>(from_page->alpha[from_alpha_index]) / 255.0) *
                    (1.0 - weight)
                : 0.0;
            const double to_alpha = to_alpha_index < to_page->alpha.size()
                ? (static_cast<double>(to_page->alpha[to_alpha_index]) / 255.0) *
                    weight
                : 0.0;
            const double output_alpha = to_alpha + from_alpha * (1.0 - to_alpha);
            const double old_coefficient = from_alpha * (1.0 - to_alpha);
            const double background_coefficient = 1.0 - output_alpha;
            const unsigned long old_pixel = XGetPixel(old_frame->image, x, y);
            const unsigned long new_pixel = XGetPixel(new_frame->image, x, y);
            const unsigned long background_pixel = XGetPixel(background, x, y);

            const auto blend = [&](unsigned long mask) {
                const double old_channel = unpackChannel(old_pixel, mask);
                const double new_channel = unpackChannel(new_pixel, mask);
                const double background_channel = unpackChannel(background_pixel, mask);
                const double channel =
                    new_channel * to_alpha +
                    old_channel * old_coefficient +
                    background_channel * background_coefficient;
                const auto clamped = static_cast<unsigned char>(
                    std::clamp(std::lround(channel), 0L, 255L));
                return packChannel(clamped, mask);
            };
            const unsigned long pixel =
                blend(red_mask) | blend(green_mask) | blend(blue_mask);
            XPutPixel(blended, x, y, pixel);
        }
    }

    XPutImage(display_, target, graphics_context, blended,
              0, 0, destination_x, destination_y,
              static_cast<unsigned int>(destination_width),
              static_cast<unsigned int>(destination_height));
    XDestroyImage(blended);
    XDestroyImage(background);
    return true;
}

bool FighterSpriteAtlasX11::drawScaled(
    Drawable target, GC graphics_context, const SpriteFrame& frame,
    int center_x, int baseline_y, int destination_width,
    int destination_height, bool flip_horizontal) const noexcept
{
    if (!graphics_context) return false;
    const ScaledFrame* scaled = getScaledFrame(
        frame, destination_width, destination_height, flip_horizontal);
    if (!scaled || !scaled->image || scaled->alpha_mask == 0) return false;

    const int destination_x = center_x - destination_width / 2;
    const int destination_y = baseline_y - destination_height;
    XSetClipMask(display_, graphics_context, scaled->alpha_mask);
    XSetClipOrigin(display_, graphics_context, destination_x, destination_y);
    XPutImage(display_, target, graphics_context, scaled->image,
              0, 0, destination_x, destination_y,
              static_cast<unsigned int>(destination_width),
              static_cast<unsigned int>(destination_height));
    XSetClipMask(display_, graphics_context, None);
    XSetClipOrigin(display_, graphics_context, 0, 0);
    return true;
}

} // namespace potreby
