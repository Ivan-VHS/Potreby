#pragma once

#include "fighter_animation.hpp"

#include <X11/Xlib.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace potreby {

class FighterSpriteAtlasX11 {
public:
    FighterSpriteAtlasX11() = default;
    ~FighterSpriteAtlasX11();
    FighterSpriteAtlasX11(const FighterSpriteAtlasX11&) = delete;
    FighterSpriteAtlasX11& operator=(const FighterSpriteAtlasX11&) = delete;

    [[nodiscard]] bool load(Display* display, int screen,
                            const std::filesystem::path& path,
                            std::string* error = nullptr);

    // Page zero is the legacy 15-pose atlas. Additional pages are loaded lazily
    // when a frame references them, so only the two active fighters consume
    // their authored animation textures.
    [[nodiscard]] bool loadPages(Display* display, int screen,
                                 const std::vector<std::filesystem::path>& paths,
                                 std::string* error = nullptr);

    void reset() noexcept;
    [[nodiscard]] bool loaded() const noexcept;
    [[nodiscard]] bool pageLoaded(std::uint16_t page) const noexcept;

    [[nodiscard]] bool draw(Drawable target, GC graphics_context,
                            const SpriteFrame& frame, int center_x,
                            int baseline_y) const noexcept;
    [[nodiscard]] bool drawScaled(Drawable target, GC graphics_context,
                                  const SpriteFrame& frame, int center_x,
                                  int baseline_y, int destination_width,
                                  int destination_height,
                                  bool flip_horizontal = false) const noexcept;
    [[nodiscard]] bool drawBlended(Drawable target, GC graphics_context,
                                   const SpriteFrame& from, const SpriteFrame& to,
                                   int center_x, int baseline_y,
                                   int destination_width, int destination_height,
                                   float progress, bool flip_horizontal = false) const noexcept;

private:
    struct AtlasPage {
        XImage* image = nullptr;
        Pixmap alpha_mask = 0;
        unsigned int width = 0;
        unsigned int height = 0;
        std::vector<unsigned char> alpha;
    };

    struct ScaledKey {
        std::uint16_t atlas_page = 0;
        int x = 0, y = 0, width = 0, height = 0;
        int destination_width = 0, destination_height = 0;
        bool flip_horizontal = false;
        [[nodiscard]] bool operator==(const ScaledKey&) const noexcept = default;
    };
    struct ScaledKeyHash {
        [[nodiscard]] std::size_t operator()(const ScaledKey& key) const noexcept;
    };
    struct ScaledFrame {
        XImage* image = nullptr;
        Pixmap alpha_mask = 0;
    };

    [[nodiscard]] bool loadPage(std::size_t index, std::string* error = nullptr) const;
    [[nodiscard]] const AtlasPage* pageFor(const SpriteFrame& frame) const noexcept;
    [[nodiscard]] const ScaledFrame* getScaledFrame(
        const SpriteFrame& frame, int destination_width,
        int destination_height, bool flip_horizontal) const noexcept;

    Display* display_ = nullptr;
    int screen_ = 0;
    std::vector<std::filesystem::path> page_paths_;
    mutable std::vector<AtlasPage> pages_;
    mutable std::unordered_map<ScaledKey, ScaledFrame, ScaledKeyHash> scaled_frames_;
};

} // namespace potreby
