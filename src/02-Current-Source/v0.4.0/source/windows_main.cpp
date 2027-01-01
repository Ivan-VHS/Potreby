// Native Windows desktop host for Potreby.
// The combat rules are shared with the Linux host; only presentation/input differ.
#include <windows.h>
#include <objidl.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <shellapi.h>

#include "arcade_presentation.hpp"
#include "cinematic_materials.hpp"
#include "fighter_motion.hpp"
#include "match_series.hpp"
#include "procedural_combat.hpp"
#include "procedural_effects.hpp"
#include "windows_data.hpp"
#include "native_policy.hpp"
#include "native_game_input.hpp"
#include "combat_planner.hpp"
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
#include "fighter_animation.hpp"
#include "animation_content_registry.hpp"
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

#pragma comment(lib, "gdiplus.lib")

namespace {
using namespace Gdiplus;
using namespace potreby;
using namespace potreby::windows_host;

constexpr int kCanvasWidth = 1280;
constexpr int kCanvasHeight = 720;
constexpr UINT_PTR kTimerId = 1;
constexpr UINT kTimerIntervalMs = 16;
constexpr std::size_t kPlayerCount = 2;

const Color kInk(255, 9, 12, 18);
const Color kPanel(238, 17, 22, 31);
const Color kPanelLight(245, 27, 34, 46);
const Color kText(255, 239, 244, 250);
const Color kMuted(255, 137, 151, 169);
Color kYellow(255, 255, 224, 54);
const Color kCyan(255, 81, 220, 245);
const Color kViolet(255, 172, 139, 255);
Color kRed(255, 255, 91, 91);
const Color kGreen(255, 115, 232, 164);

enum class Screen : std::uint8_t {
    Title,
    FighterSelect,
    ArenaSelect,
    Planner,
    Fight,
    RoundResult,
    MatchResult
};

enum class GameMode : std::uint8_t {
    Arcade,
    Versus,
    Training
};

Color rgb(std::uint32_t value, BYTE alpha = 255)
{
    return Color(alpha,
        static_cast<BYTE>((value >> 16u) & 0xffu),
        static_cast<BYTE>((value >> 8u) & 0xffu),
        static_cast<BYTE>(value & 0xffu));
}

Color darken(Color value, float amount)
{
    const auto channel = [amount](BYTE v) {
        const float result = static_cast<float>(v) * (1.0F - amount);
        return static_cast<BYTE>(std::clamp(result, 0.0F, 255.0F));
    };
    return Color(value.GetA(), channel(value.GetR()),
                 channel(value.GetG()), channel(value.GetB()));
}

std::wstring widen(const wchar_t* value)
{
    return value ? std::wstring(value) : std::wstring{};
}

std::wstring widen(std::string_view value)
{
    if (value.empty()) return {};
    const int required = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0) {
        std::wstring fallback;
        fallback.reserve(value.size());
        for (const unsigned char c : value) fallback.push_back(static_cast<wchar_t>(c));
        return fallback;
    }
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), required);
    return result;
}

void drawText(Graphics& graphics, std::wstring_view value,
              REAL x, REAL y, REAL width, REAL height, REAL size,
              const Color& color, bool bold = false,
              StringAlignment alignment = StringAlignmentNear)
{
    if (value.empty()) return;
    FontFamily family(L"Segoe UI");
    Font font(&family, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    SolidBrush brush(color);
    StringFormat format;
    format.SetAlignment(alignment);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    const RectF bounds(x, y, width, height);
    graphics.DrawString(value.data(), static_cast<INT>(value.size()),
                        &font, bounds, &format, &brush);
}

void fillRound(Graphics& graphics, const RectF& rect,
               REAL radius, const Color& color)
{
    GraphicsPath path;
    const REAL diameter = radius * 2.0F;
    path.AddArc(rect.X, rect.Y, diameter, diameter, 180.0F, 90.0F);
    path.AddArc(rect.X + rect.Width - diameter, rect.Y,
                diameter, diameter, 270.0F, 90.0F);
    path.AddArc(rect.X + rect.Width - diameter,
                rect.Y + rect.Height - diameter,
                diameter, diameter, 0.0F, 90.0F);
    path.AddArc(rect.X, rect.Y + rect.Height - diameter,
                diameter, diameter, 90.0F, 90.0F);
    path.CloseFigure();
    SolidBrush brush(color);
    graphics.FillPath(&brush, &path);
}

void strokeRound(Graphics& graphics, const RectF& rect, REAL radius,
                 const Color& color, REAL width)
{
    GraphicsPath path;
    const REAL diameter = radius * 2.0F;
    path.AddArc(rect.X, rect.Y, diameter, diameter, 180.0F, 90.0F);
    path.AddArc(rect.X + rect.Width - diameter, rect.Y,
                diameter, diameter, 270.0F, 90.0F);
    path.AddArc(rect.X + rect.Width - diameter,
                rect.Y + rect.Height - diameter,
                diameter, diameter, 0.0F, 90.0F);
    path.AddArc(rect.X, rect.Y + rect.Height - diameter,
                diameter, diameter, 90.0F, 90.0F);
    path.CloseFigure();
    Pen pen(color, width);
    graphics.DrawPath(&pen, &path);
}

void fillGradient(Graphics& graphics, const RectF& rect,
                  const Color& first, const Color& second)
{
    LinearGradientBrush brush(rect, first, second, LinearGradientModeVertical);
    graphics.FillRectangle(&brush, rect);
}

void drawPanel(Graphics& graphics, const RectF& rect,
               const Color& edge = Color(130, 105, 132, 153))
{
    if (rect.Width <= 4.0F || rect.Height <= 4.0F) return;

    const RectF shadow(rect.X + 3.0F, rect.Y + 4.0F,
                       rect.Width, rect.Height);
    fillRound(graphics, shadow, 17.0F, kInk);

    // Raised outer rim and recessed face keep the native game UI tactile
    // without adding motion or decoration to the combat field itself.
    fillRound(graphics, rect, 16.0F, kPanelLight);
    const RectF face(rect.X + 1.0F, rect.Y + 1.0F,
                     rect.Width - 2.0F, rect.Height - 2.0F);
    fillRound(graphics, face, 15.0F, kPanel);

    Pen upperEdge(Color(115, 255, 255, 255), 1.0F);
    graphics.DrawLine(&upperEdge, rect.X + 18.0F, rect.Y + 1.0F,
                      rect.GetRight() - 18.0F, rect.Y + 1.0F);
    Pen lowerEdge(Color(120, 0, 0, 0), 1.0F);
    graphics.DrawLine(&lowerEdge, rect.X + 12.0F, rect.GetBottom() - 1.0F,
                      rect.GetRight() - 12.0F, rect.GetBottom() - 1.0F);

    strokeRound(graphics, rect, 16.0F, edge, 1.0F);
}

Color actionColor(CombatAction action)
{
    switch (action) {
    case CombatAction::Hand: return kYellow;
    case CombatAction::Foot: return kCyan;
    case CombatAction::Guard: return kViolet;
    }
    return kMuted;
}

std::wstring actionLabel(CombatAction action)
{
    switch (action) {
    case CombatAction::Hand: return L"HAND";
    case CombatAction::Foot: return L"FOOT";
    case CombatAction::Guard: return L"GUARD";
    }
    return L"—";
}

wchar_t actionCode(CombatAction action)
{
    switch (action) {
    case CombatAction::Hand: return L'H';
    case CombatAction::Foot: return L'F';
    case CombatAction::Guard: return L'G';
    }
    return L'?';
}

std::string narrow(std::wstring_view value)
{
    std::string result;
    result.reserve(value.size());
    for (const wchar_t character : value) {
        result.push_back(character >= 0 && character <= 0x7f
            ? static_cast<char>(character) : '?');
    }
    return result;
}

FighterCombatDefinition definitionFor(std::size_t index)
{
    const auto& fighter = kFighters[std::min(index, kFighters.size() - 1)];
    FighterCombatDefinition definition{
        narrow(fighter.name),
        fighter.max_health,
        fighter.hand_damage,
        fighter.foot_damage,
        fighter.movement_speed,
        fighter.guard_strength
    };
    definition.signature_input = narrow(fighter.signature_input);
    definition.signature_name = narrow(fighter.signature_name);
    definition.signature_damage = fighter.signature_damage;
    definition.desperation_input = narrow(fighter.desperation_input);
    return definition;
}

std::uint32_t nextRandom(std::uint32_t& state)
{
    if (state == 0) state = 0x50545242u;
    state ^= state << 13u;
    state ^= state >> 17u;
    state ^= state << 5u;
    return state;
}

class GameApp {
public:
    HWND window = nullptr;

    void initialize(HWND hwnd)
    {
        window = hwnd;
        loadFighterAtlases();
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
        register_potreby_authored_animation_content(authored_animation_catalog_);
        loadAuthoredAnimationPages();
#endif
        last_frame_ = std::chrono::steady_clock::now();
    }

    void onTimer()
    {
        const auto now = std::chrono::steady_clock::now();
        const std::chrono::duration<double> elapsed = now - last_frame_;
        last_frame_ = now;
        ++presentation_ticks_;

        if (screen_ == Screen::Fight && !paused_) {
            series_.advance(std::min(elapsed.count(), 0.25));
            arcade_presentation_.synchronize(series_.combat().debug_snapshot(),
                                             series_.combat().events());
            if (series_.phase() == MatchPhase::RoundResult)
                screen_ = Screen::RoundResult;
            else if (series_.phase() == MatchPhase::MatchResult)
                screen_ = Screen::MatchResult;
        }
    }

    void onKey(WPARAM key)
    {
        switch (screen_) {
        case Screen::Title:
            if (key == '1') chooseMode(GameMode::Arcade);
            else if (key == '2') chooseMode(GameMode::Versus);
            else if (key == '3') chooseMode(GameMode::Training);
            else if (key == VK_RETURN) chooseMode(GameMode::Arcade);
            else if (key == VK_ESCAPE) PostMessageW(window, WM_CLOSE, 0, 0);
            break;

        case Screen::FighterSelect:
            handleFighterSelectKey(key);
            break;

        case Screen::ArenaSelect:
            if (key == VK_LEFT || key == '[') {
                arena_index_ = (arena_index_ + kArenas.size() - 1) % kArenas.size();
            } else if (key == VK_RIGHT || key == ']') {
                arena_index_ = (arena_index_ + 1) % kArenas.size();
            } else if (key == VK_RETURN) {
                beginMatch();
            } else if (key == VK_ESCAPE) {
                screen_ = Screen::FighterSelect;
            }
            break;

        case Screen::Planner:
            handlePlannerKey(key);
            break;

        case Screen::Fight:
            if (key == VK_F3) show_combat_debug_ = !show_combat_debug_;
            else if (key == VK_ESCAPE) paused_ = !paused_;
            else if (key == VK_RETURN && paused_) paused_ = false;
            break;

        case Screen::RoundResult:
            if (key == VK_RETURN) beginNextRound();
            else if (key == VK_ESCAPE) screen_ = Screen::Title;
            break;

        case Screen::MatchResult:
            if (key == VK_RETURN || key == 'M') screen_ = Screen::Title;
            else if (key == 'R') rematch();
            break;
        }
        invalidate();
    }

    void onMouse(float x, float y)
    {
        if (screen_ == Screen::Title) {
            if (y >= 390.0F && y < 455.0F) chooseMode(GameMode::Arcade);
            else if (y >= 465.0F && y < 530.0F) chooseMode(GameMode::Versus);
            else if (y >= 540.0F && y < 605.0F) chooseMode(GameMode::Training);
            invalidate();
            return;
        }

        if (screen_ == Screen::FighterSelect) {
            const int row = static_cast<int>((y - 194.0F) / 90.0F);
            if (row >= 0 && row < 5 && y >= 194.0F) {
                const int row_count = row == 4 ? 5 : 6;
                const REAL row_start = row == 4 ? 174.0F : 80.0F;
                const int column = static_cast<int>(
                    (x - row_start) / 188.0F);
                if (column >= 0 && column < row_count &&
                    x >= row_start && x < row_start +
                        static_cast<REAL>(row_count - 1) * 188.0F + 180.0F) {
                    const int index = row * 6 + column;
                    if (index < static_cast<int>(kFighters.size()))
                        selected_[0] = index;
                }
            }
            if (y > 640.0F && y < 700.0F) confirmFighters();
            invalidate();
            return;
        }

        if (screen_ == Screen::ArenaSelect) {
            const int column = static_cast<int>((x - 70.0F) / 380.0F);
            const int row = static_cast<int>((y - 190.0F) / 150.0F);
            if (column >= 0 && column < 3 && row >= 0 && row < 3 &&
                x >= 70.0F && y >= 190.0F) {
                const int index = row * 3 + column;
                if (index < static_cast<int>(kArenas.size()))
                    arena_index_ = static_cast<std::size_t>(index);
            }
            if (y > 640.0F && y < 700.0F) beginMatch();
            invalidate();
            return;
        }

        if (screen_ == Screen::Planner) {
            if (y >= 255.0F && y < 340.0F) {
                const int slot = static_cast<int>((x - 55.0F) / 146.0F);
                if (slot >= 0 && slot < 8) draft_cursor_[0] = slot;
            } else if (y >= 370.0F && y < 455.0F && mode_ == GameMode::Versus) {
                const int slot = static_cast<int>((x - 55.0F) / 146.0F);
                if (slot >= 0 && slot < 8) draft_cursor_[1] = slot;
            } else if (y >= 520.0F && y < 610.0F) {
                if (x >= 54.0F && x < 436.0F) applyAction(active_drafter_, CombatAction::Hand);
                else if (x >= 449.0F && x < 831.0F) applyAction(active_drafter_, CombatAction::Foot);
                else if (x >= 844.0F && x < 1226.0F) applyAction(active_drafter_, CombatAction::Guard);
            } else if (y >= 625.0F && y < 700.0F && readyToFight()) {
                launchRound();
            }
            invalidate();
        }
    }

    void paint(HDC hdc)
    {
        Graphics graphics(hdc);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        graphics.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);

        RECT client{};
        GetClientRect(window, &client);
        const float width = static_cast<float>(client.right - client.left);
        const float height = static_cast<float>(client.bottom - client.top);
        const float scale = std::min(width / static_cast<float>(kCanvasWidth),
                                     height / static_cast<float>(kCanvasHeight));
        const float offset_x = (width - static_cast<float>(kCanvasWidth) * scale) * 0.5F;
        const float offset_y = (height - static_cast<float>(kCanvasHeight) * scale) * 0.5F;
        Matrix transform(scale, 0.0F, 0.0F, scale, offset_x, offset_y);
        graphics.SetTransform(&transform);

        drawBackground(graphics);
        switch (screen_) {
        case Screen::Title: drawTitle(graphics); break;
        case Screen::FighterSelect: drawFighterSelect(graphics); break;
        case Screen::ArenaSelect: drawArenaSelect(graphics); break;
        case Screen::Planner: drawPlanner(graphics); break;
        case Screen::Fight: drawFight(graphics); break;
        case Screen::RoundResult: drawRoundResult(graphics); break;
        case Screen::MatchResult: drawMatchResult(graphics); break;
        }
    }

    void releaseGraphicsResources() noexcept
    {
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
        for (auto& page : authored_animation_pages_) page.reset();
        authored_animation_pages_.clear();
        authored_animation_page_paths_.clear();
#endif
        original_portrait_atlas_.reset();
        expanded_pose_atlas_.reset();
    }

private:
    Screen screen_ = Screen::Title;
    GameMode mode_ = GameMode::Arcade;
    std::unique_ptr<Image> original_portrait_atlas_;
    std::unique_ptr<Image> expanded_pose_atlas_;
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
    AnimationCatalog authored_animation_catalog_{kFighters.size()};
    std::array<AnimationPlayer, kPlayerCount> authored_animation_players_{};
    std::array<int, kPlayerCount> bound_animation_fighters_{{-1, -1}};
    std::array<std::uint64_t, kPlayerCount> animation_simulation_ticks_{{0, 0}};
    std::vector<std::filesystem::path> authored_animation_page_paths_{};
    std::vector<std::unique_ptr<Image>> authored_animation_pages_{};
#endif
    std::array<int, 2> selected_{{0, 19}};
    std::size_t arena_index_ = 0;
    MatchSeries series_{};
    ai::NativePolicyWorker native_policy_{};
    std::array<ProceduralCombat::Plan, kPlayerCount> plans_{};
    std::array<std::array<bool, kCombatCellCount>, kPlayerCount> filled_{};
    std::array<int, kPlayerCount> filled_count_{{0, 0}};
    std::array<int, kPlayerCount> draft_cursor_{{0, 0}};
    int active_drafter_ = 0;
    bool paused_ = false;
    bool show_combat_debug_ = false;
    std::uint32_t match_seed_ = 0x20261230u;
    std::uint64_t presentation_ticks_ = 0;
    std::chrono::steady_clock::time_point last_frame_{};
    ProceduralEffects effects_{};
    std::array<SecondaryMotionChain, kPlayerCount> secondary_motion_{};
    std::uint64_t last_fx_event_sequence_ = 0U;

    void invalidate()
    {
        if (window) InvalidateRect(window, nullptr, FALSE);
    }

#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
    void loadAuthoredAnimationPages()
    {
        std::filesystem::path page_list_path{
            POTREBY_AUTHORED_ANIMATION_PAGE_LIST};
        if (!std::filesystem::is_regular_file(page_list_path)) {
            std::array<wchar_t, 32768> executable{};
            const DWORD length = GetModuleFileNameW(
                nullptr, executable.data(),
                static_cast<DWORD>(executable.size()));
            if (length == 0 || length >= executable.size()) return;
            const std::filesystem::path directory(
                std::wstring(executable.data(), static_cast<std::size_t>(length)));
            page_list_path = directory.parent_path() / L"assets" / L"fighters" /
                L"authored-atlases" / L"atlas-pages.txt";
        }

        std::ifstream page_list(page_list_path);
        if (!page_list) return;

        authored_animation_page_paths_.clear();
        authored_animation_page_paths_.emplace_back();
        std::string page_name;
        while (std::getline(page_list, page_name)) {
            if (!page_name.empty() && page_name.back() == '\r')
                page_name.pop_back();
            if (page_name.empty() || page_name.front() == '#') continue;
            authored_animation_page_paths_.push_back(
                page_list_path.parent_path() / std::filesystem::u8path(page_name));
        }
        authored_animation_pages_.clear();
        authored_animation_pages_.resize(authored_animation_page_paths_.size());
    }

    [[nodiscard]] Image* authoredAnimationPage(std::uint16_t page)
    {
        if (page == 0) return expanded_pose_atlas_.get();
        const std::size_t index = static_cast<std::size_t>(page);
        if (index >= authored_animation_page_paths_.size() ||
            index >= authored_animation_pages_.size()) return nullptr;

        auto& image = authored_animation_pages_[index];
        if (!image) {
            image = std::make_unique<Image>(
                authored_animation_page_paths_[index].c_str());
            if (image->GetLastStatus() != Ok) {
                image.reset();
                return nullptr;
            }
        }
        return image.get();
    }

    [[nodiscard]] bool drawAuthoredAnimationFrame(
        Graphics& graphics, const SpriteFrame& source_frame,
        REAL center_x, REAL floor_y, REAL scale,
        bool face_right, float opacity)
    {
        SpriteFrame frame = source_frame;
        if (!face_right) {
            if (frame.left_x < 0 || frame.left_y < 0) return false;
            frame.x = frame.left_x;
            frame.y = frame.left_y;
        }
        if (frame.x < 0 || frame.y < 0 || frame.width <= 0 || frame.height <= 0)
            return false;

        Image* atlas = authoredAnimationPage(frame.atlas_page);
        if (!atlas || atlas->GetLastStatus() != Ok) return false;
        const auto source_right = static_cast<unsigned long long>(frame.x) +
                                  static_cast<unsigned long long>(frame.width);
        const auto source_bottom = static_cast<unsigned long long>(frame.y) +
                                   static_cast<unsigned long long>(frame.height);
        if (source_right > atlas->GetWidth() || source_bottom > atlas->GetHeight())
            return false;

        const REAL width = static_cast<REAL>(frame.width) * scale;
        const REAL height = static_cast<REAL>(frame.height) * scale;
        const RectF destination(center_x - width * 0.5F,
                                floor_y - height, width, height);
        if (opacity >= 0.999F) {
            return graphics.DrawImage(
                atlas, destination, static_cast<REAL>(frame.x),
                static_cast<REAL>(frame.y), static_cast<REAL>(frame.width),
                static_cast<REAL>(frame.height), UnitPixel) == Ok;
        }

        ColorMatrix color_matrix{};
        color_matrix.m[0][0] = 1.0F;
        color_matrix.m[1][1] = 1.0F;
        color_matrix.m[2][2] = 1.0F;
        color_matrix.m[3][3] = std::clamp(opacity, 0.0F, 1.0F);
        color_matrix.m[4][4] = 1.0F;
        ImageAttributes attributes;
        if (attributes.SetColorMatrix(&color_matrix) != Ok) return false;
        return graphics.DrawImage(
            atlas, &destination, static_cast<REAL>(frame.x),
            static_cast<REAL>(frame.y), static_cast<REAL>(frame.width),
            static_cast<REAL>(frame.height), UnitPixel, &attributes) == Ok;
    }

    [[nodiscard]] bool drawAuthoredFighter(
        Graphics& graphics, int player, std::size_t fighter_index,
        const FighterCombatState& state, CombatAction action,
        REAL floor_y, REAL scale, const Color& accent)
    {
        auto& animation = authored_animation_players_[
            static_cast<std::size_t>(player)];
        const int fighter_id = static_cast<int>(fighter_index);
        if (bound_animation_fighters_[static_cast<std::size_t>(player)] != fighter_id) {
            animation.bind(authored_animation_catalog_, fighter_index);
            bound_animation_fighters_[static_cast<std::size_t>(player)] = fighter_id;
            animation_simulation_ticks_[static_cast<std::size_t>(player)] = 0;
        }

        const AnimationClip requested = clipForCombatMotion(
            state.motion, action, 0, state.special_attack, state.ultimate_attack);
        (void)animation.play(requested);

        const std::uint64_t simulation_tick =
            series_.combat().debug_snapshot().authoritative_tick;
        auto& previous_tick =
            animation_simulation_ticks_[static_cast<std::size_t>(player)];
        if (simulation_tick < previous_tick) {
            // A new round/match may restart the local combat tick counter.
            previous_tick = simulation_tick;
        } else if (simulation_tick > previous_tick) {
            const std::uint64_t elapsed = simulation_tick - previous_tick;
            animation.advance(static_cast<std::uint32_t>(
                std::min<std::uint64_t>(elapsed,
                    std::numeric_limits<std::uint32_t>::max())));
            previous_tick = simulation_tick;
        }

        if (!animation.productionReady()) return false;
        const SpriteFrame* current = animation.currentFrame();
        if (!current) return false;

        SolidBrush shadow(Color(115, 0, 0, 0));
        const REAL center_x = static_cast<REAL>(state.x);
        const REAL sprite_baseline =
            floor_y - static_cast<REAL>(state.jump_height);
        graphics.FillEllipse(&shadow, center_x - 49.0F,
                             floor_y - 10.0F, 98.0F, 17.0F);

        const SpriteFrame* previous = animation.previousFrame();
        if (animation.transitioning() && previous) {
            const float progress = animation.transitionProgress();
            (void)drawAuthoredAnimationFrame(
                graphics, *previous, center_x, sprite_baseline, scale,
                state.facing > 0, 1.0F - progress);
            if (!drawAuthoredAnimationFrame(
                    graphics, *current, center_x, sprite_baseline, scale,
                    state.facing > 0, progress)) return false;
        } else if (!drawAuthoredAnimationFrame(
                       graphics, *current, center_x, sprite_baseline, scale,
                       state.facing > 0, 1.0F)) {
            return false;
        }

        drawText(graphics, widen(kFighters[fighter_index].name),
                 center_x - 80.0F, floor_y + 9.0F, 160.0F, 22.0F,
                 12.0F, accent, true, StringAlignmentCenter);
        return true;
    }
#endif

    void loadFighterAtlases()
    {
        std::array<wchar_t, 32768> executable{};
        const DWORD length = GetModuleFileNameW(
            nullptr, executable.data(), static_cast<DWORD>(executable.size()));
        if (length == 0 || length >= executable.size()) return;

        const std::filesystem::path directory(
            std::wstring(executable.data(), static_cast<std::size_t>(length)));
        const auto load_image = [](const std::filesystem::path& path) {
            auto image = std::make_unique<Image>(path.c_str());
            if (image->GetLastStatus() != Ok) return std::unique_ptr<Image>{};
            return image;
        };

        const auto asset_directory = directory.parent_path() /
            L"assets" / L"fighters";
        original_portrait_atlas_ = load_image(
            asset_directory / L"fighters_atlas.png");
        expanded_pose_atlas_ = load_image(
            asset_directory / L"combat_pose_atlas.png");
    }

    void drawFighterPortrait(Graphics& graphics, std::size_t index,
                             const RectF& destination) const
    {
        if (index >= kFighters.size()) return;
        const auto& fighter = kFighters[index];
        Image* atlas = fighter.expanded_portrait
            ? expanded_pose_atlas_.get() : original_portrait_atlas_.get();
        const int cell_size = fighter.expanded_portrait ? 128 : 64;
        const int columns = fighter.expanded_portrait ? 5 : 4;
        const int source_x = (fighter.portrait_index % columns) * cell_size;
        const int source_y = (fighter.portrait_index / columns) * cell_size;

        if (atlas && atlas->GetLastStatus() == Ok &&
            atlas->GetWidth() >= static_cast<UINT>(source_x + cell_size) &&
            atlas->GetHeight() >= static_cast<UINT>(source_y + cell_size)) {
            graphics.DrawImage(atlas, destination,
                static_cast<REAL>(source_x), static_cast<REAL>(source_y),
                static_cast<REAL>(cell_size), static_cast<REAL>(cell_size),
                UnitPixel);
        } else {
            const Color authored_accent = rgb(fighter.accent);
            fillRound(graphics, destination, 7.0F,
                Color(230, accent.GetR(), accent.GetG(), accent.GetB()));
            const std::wstring fallback = widen(fighter.name);
            drawText(graphics, fallback.empty() ? L"?" : fallback.substr(0, 1),
                destination.X, destination.Y, destination.Width, destination.Height,
                22.0F, kText, true, StringAlignmentCenter);
        }
        strokeRound(graphics, destination, 7.0F,
                    Color(165, 217, 228, 238), 1.0F);
    }

    void chooseMode(GameMode mode)
    {
        mode_ = mode;
        selected_[0] = 0;
        selected_[1] = 19;
        screen_ = Screen::FighterSelect;
    }

    void handleFighterSelectKey(WPARAM key)
    {
        if (key == VK_ESCAPE) {
            screen_ = Screen::Title;
            return;
        }
        if (key == VK_LEFT) selected_[0] = (selected_[0] + 28) % 29;
        else if (key == VK_RIGHT) selected_[0] = (selected_[0] + 1) % 29;
        else if (key == VK_UP) selected_[0] = (selected_[0] + 29 - 6) % 29;
        else if (key == VK_DOWN) selected_[0] = (selected_[0] + 6) % 29;
        else if (mode_ == GameMode::Versus && key == 'J')
            selected_[1] = (selected_[1] + 28) % 29;
        else if (mode_ == GameMode::Versus && key == 'L')
            selected_[1] = (selected_[1] + 1) % 29;
        else if (mode_ == GameMode::Versus && key == 'I')
            selected_[1] = (selected_[1] + 29 - 6) % 29;
        else if (mode_ == GameMode::Versus && key == 'K')
            selected_[1] = (selected_[1] + 6) % 29;
        else if (key == VK_RETURN) confirmFighters();
    }

    void confirmFighters()
    {
        if (mode_ != GameMode::Versus)
            selected_[1] = (selected_[0] + 8) % 29;
        if (selected_[0] == selected_[1])
            selected_[1] = (selected_[1] + 1) % 29;
        screen_ = Screen::ArenaSelect;
    }

    void beginMatch()
    {
        ProceduralCombatConfig config{};
        config.player_one = definitionFor(static_cast<std::size_t>(selected_[0]));
        config.player_two = definitionFor(static_cast<std::size_t>(selected_[1]));
        config.arena_width = kCanvasWidth;
        config.player_one_start_x = 380;
        config.player_two_start_x = 900;
        config.min_cell_seconds = 5;
        config.max_cell_seconds = 15;
        config.seed = match_seed_++;
        series_.begin(config);
        arcade_presentation_.reset(config.seed);
        prepareDraft();
    }

    void prepareDraft()
    {
        for (std::size_t player = 0; player < kPlayerCount; ++player) {
            plans_[player].fill(CombatAction::Guard);
            filled_[player].fill(false);
            filled_count_[player] = 0;
            draft_cursor_[player] = 0;
        }
        active_drafter_ = 0;
        paused_ = false;

        if (mode_ != GameMode::Versus) {
            plans_[1].fill(CombatAction::Guard);
            filled_[1].fill(true);
            filled_count_[1] = static_cast<int>(kCombatCellCount);
        }
        screen_ = Screen::Planner;
    }

    ProceduralCombat::Plan makeCpuPlan()
    {
        CombatPlanningContext context{};
        context.distance_units = 520;
        context.own_health_permille = 1000;
        context.opponent_health_permille = 1000;
        context.difficulty = 1;
        context.seed = match_seed_ ^
            (static_cast<std::uint32_t>(series_.current_round()) * 0x9E3779B9u) ^
            (static_cast<std::uint32_t>(selected_[0] + 1) * 0x85EBCA6Bu) ^
            static_cast<std::uint32_t>(selected_[1] + 1);
        context.observed_opponent_plan = plans_[0];

        // Both desktop hosts use the same seeded C++ fallback. The ONNX
        // worker may replace this plan only after validating every output.
        const auto fallback = CombatPlanner::make_smart_plan(context);

        ai::NativePolicyObservation observation{};
        observation.distance_units = context.distance_units;
        observation.own_health_permille = context.own_health_permille;
        observation.opponent_health_permille = context.opponent_health_permille;
        observation.difficulty = context.difficulty;
        observation.observed_opponent_plan = context.observed_opponent_plan;

        const auto prediction = native_policy_.predict(observation);
        return prediction.succeeded() ? prediction.plan : fallback;
    }

    void handlePlannerKey(WPARAM key)
    {
        if (key == VK_ESCAPE) {
            screen_ = Screen::FighterSelect;
            return;
        }
        if (key == VK_TAB && mode_ == GameMode::Versus) {
            active_drafter_ = 1 - active_drafter_;
            return;
        }
        if (key == VK_BACK) {
            undoAction(0);
            return;
        }
        if (key == VK_DELETE && mode_ == GameMode::Versus) {
            undoAction(1);
            return;
        }
        if (key == 'Z') applyAction(0, combatActionForPlannerButton(PlannerButton::Hand));
        else if (key == 'X') applyAction(0, combatActionForPlannerButton(PlannerButton::Foot));
        else if (key == 'C') applyAction(0, combatActionForPlannerButton(PlannerButton::Guard));
        else if (mode_ == GameMode::Versus && key == 'N')
            applyAction(1, combatActionForPlannerButton(PlannerButton::Hand));
        else if (mode_ == GameMode::Versus && key == 'M')
            applyAction(1, combatActionForPlannerButton(PlannerButton::Foot));
        else if (mode_ == GameMode::Versus && key == VK_OEM_COMMA)
            applyAction(1, combatActionForPlannerButton(PlannerButton::Guard));
        else if (key == VK_RETURN && readyToFight())
            launchRound();
    }

    void applyAction(int player, CombatAction action)
    {
        if (player < 0 || player > 1) return;
        if (player == 1 && mode_ != GameMode::Versus) return;
        const std::size_t index = static_cast<std::size_t>(player);
        if (filled_count_[index] >= static_cast<int>(kCombatCellCount)) return;

        int slot = draft_cursor_[index];
        if (slot < 0 || slot >= static_cast<int>(kCombatCellCount) ||
            filled_[index][static_cast<std::size_t>(slot)]) {
            slot = nextEmptySlot(player, 0);
        }
        if (slot < 0) return;

        const auto cell = static_cast<std::size_t>(slot);
        plans_[index][cell] = action;
        if (!filled_[index][cell]) {
            filled_[index][cell] = true;
            ++filled_count_[index];
        }
        draft_cursor_[index] = nextEmptySlot(player, slot + 1);
        if (draft_cursor_[index] < 0) draft_cursor_[index] = slot;
        if (mode_ != GameMode::Versus && player == 0 &&
            filled_count_[0] == static_cast<int>(kCombatCellCount)) {
            plans_[1] = makeCpuPlan();
        }
        if (readyToFight() && mode_ != GameMode::Versus) launchRound();
    }

    int nextEmptySlot(int player, int start) const
    {
        const auto& slots = filled_[static_cast<std::size_t>(player)];
        for (int offset = 0; offset < static_cast<int>(kCombatCellCount); ++offset) {
            const int index = (start + offset) % static_cast<int>(kCombatCellCount);
            if (!slots[static_cast<std::size_t>(index)]) return index;
        }
        return -1;
    }

    void undoAction(int player)
    {
        if (player < 0 || player > 1) return;
        const std::size_t index = static_cast<std::size_t>(player);
        if (filled_count_[index] <= 0) return;
        for (int slot = static_cast<int>(kCombatCellCount) - 1; slot >= 0; --slot) {
            const auto cell = static_cast<std::size_t>(slot);
            if (filled_[index][cell]) {
                filled_[index][cell] = false;
                plans_[index][cell] = CombatAction::Guard;
                --filled_count_[index];
                draft_cursor_[index] = slot;
                break;
            }
        }
    }

    bool readyToFight() const noexcept
    {
        return filled_count_[0] == static_cast<int>(kCombatCellCount) &&
            filled_count_[1] == static_cast<int>(kCombatCellCount);
    }

    void launchRound()
    {
        if (!readyToFight() || series_.phase() != MatchPhase::Planning) return;
        try {
            arcade_presentation_.begin_match(match_seed_);
            last_arcade_event_sequence_ = 0;
            presentation_ticks_ = 0;
            series_.start_round(plans_[0], plans_[1]);
            const std::uint32_t round_seed = match_seed_ ^
                (static_cast<std::uint32_t>(series_.current_round()) * 0x9E3779B9u);
            arcade_presentation_.reset(round_seed);
            screen_ = Screen::Fight;
            paused_ = false;
        } catch (...) {
            MessageBoxW(window, L"The round plan could not be started.",
                        L"Potreby", MB_ICONERROR | MB_OK);
        }
    }

    void beginNextRound()
    {
        try {
            series_.prepare_next_round();
            prepareDraft();
        } catch (...) {
            screen_ = Screen::MatchResult;
        }
    }

    void rematch()
    {
        beginMatch();
    }

    void drawBackground(Graphics& graphics) const
    {
        const RectF full(0.0F, 0.0F,
                         static_cast<REAL>(kCanvasWidth),
                         static_cast<REAL>(kCanvasHeight));
        fillGradient(graphics, full, Color(255, 10, 15, 25),
                     Color(255, 4, 6, 11));

        for (int i = 0; i < 22; ++i) {
            const float x = static_cast<float>((i * 173 + 41) % kCanvasWidth);
            const float y = static_cast<float>((i * 97 + 29) % 440);
            const float radius = 1.0F + static_cast<float>(i % 3);
            SolidBrush glow(Color(static_cast<BYTE>(18 + (i % 4) * 8),
                120, 170, 205));
            graphics.FillEllipse(&glow, x, y, radius, radius);
        }
        Pen grid(Color(18, 127, 159, 184), 1.0F);
        for (int x = 0; x <= kCanvasWidth; x += 80)
            graphics.DrawLine(&grid, static_cast<REAL>(x), 0.0F,
                              static_cast<REAL>(x), static_cast<REAL>(kCanvasHeight));
        for (int y = 80; y <= kCanvasHeight; y += 80)
            graphics.DrawLine(&grid, 0.0F, static_cast<REAL>(y),
                              static_cast<REAL>(kCanvasWidth), static_cast<REAL>(y));
        drawText(graphics, L"POTREBY  /  TACTICAL ARCADE", 32.0F, 18.0F,
                 420.0F, 28.0F, 14.0F, kMuted, true);
    }

    void drawTitle(Graphics& graphics) const
    {
        fillRound(graphics, RectF(86.0F, 105.0F, 1108.0F, 565.0F),
                  28.0F, Color(225, 11, 16, 25));
        strokeRound(graphics, RectF(86.0F, 105.0F, 1108.0F, 565.0F),
                    28.0F, Color(125, 255, 224, 54), 1.5F);

        drawText(graphics, L"POTREBY", 140.0F, 142.0F, 1000.0F, 105.0F,
                 78.0F, kText, true, StringAlignmentCenter);
        drawText(graphics, L"PLAN EIGHT. READ THE OPPONENT. OWN THE ROUND.",
                 180.0F, 248.0F, 920.0F, 38.0F, 18.0F, kYellow, true,
                 StringAlignmentCenter);
        drawText(graphics, L"Three actions. Eight locked cells. Up to three rounds.",
                 180.0F, 293.0F, 920.0F, 34.0F, 17.0F, kMuted, false,
                 StringAlignmentCenter);

        drawMenuChoice(graphics, 390.0F, L"1   ARCADE", L"Solo plan vs adaptive CPU", kYellow);
        drawMenuChoice(graphics, 468.0F, L"2   LOCAL VERSUS", L"Two players. One screen. Two plans.", kCyan);
        drawMenuChoice(graphics, 546.0F, L"3   TRAINING", L"Practice the eight-slot tactical loop", kViolet);

        drawText(graphics, L"ENTER  ARCADE     1 / 2 / 3  SELECT MODE     ESC  QUIT",
                 160.0F, 638.0F, 960.0F, 28.0F, 13.0F, kMuted, true,
                 StringAlignmentCenter);
        drawText(graphics, L"29 FIGHTERS     9 ARENAS     DETERMINISTIC 60 HZ COMBAT",
                 160.0F, 674.0F, 960.0F, 22.0F, 11.0F, Color(255, 92, 111, 130),
                 true, StringAlignmentCenter);
    }

    void drawMenuChoice(Graphics& graphics, REAL y, std::wstring_view title,
                        std::wstring_view subtitle, const Color& accent) const
    {
        const RectF rect(285.0F, y, 710.0F, 62.0F);
        fillRound(graphics, rect, 13.0F, Color(235, 24, 32, 44));
        strokeRound(graphics, rect, 13.0F, Color(150, accent.GetR(),
            accent.GetG(), accent.GetB()), 1.2F);
        fillRound(graphics, RectF(302.0F, y + 13.0F, 5.0F, 36.0F), 2.0F, accent);
        drawText(graphics, title, 326.0F, y + 3.0F, 390.0F, 29.0F,
                 20.0F, kText, true);
        drawText(graphics, subtitle, 326.0F, y + 31.0F, 630.0F, 23.0F,
                 13.0F, kMuted, false);
    }

    void drawFighterSelect(Graphics& graphics) const
    {
        drawText(graphics, L"CHOOSE YOUR FIGHTER", 70.0F, 62.0F,
                 1140.0F, 64.0F, 34.0F, kText, true);
        drawText(graphics, mode_ == GameMode::Versus
            ? L"P1: ARROWS     P2: I / J / K / L     ENTER: CONFIRM"
            : L"ARROWS: SELECT     ENTER: CONFIRM",
            72.0F, 126.0F, 1120.0F, 30.0F, 14.0F, kMuted, true);

        for (std::size_t index = 0; index < kFighters.size(); ++index) {
            const int column = static_cast<int>(index % 6);
            const int row = static_cast<int>(index / 6);
            const REAL row_start = row == 4 ? 174.0F : 80.0F;
            const REAL x = row_start + static_cast<REAL>(column) * 188.0F;
            const REAL y = 194.0F + static_cast<REAL>(row) * 90.0F;
            const auto& fighter = kFighters[index];
            const Color accent = rgb(fighter.accent);
            const RectF card(x, y, 180.0F, 80.0F);
            fillRound(graphics, card, 11.0F, Color(235, 18, 25, 36));
            strokeRound(graphics, card, 11.0F,
                index == static_cast<std::size_t>(selected_[0]) ? kYellow :
                (mode_ == GameMode::Versus &&
                 index == static_cast<std::size_t>(selected_[1]) ? kCyan :
                 Color(85, 111, 132, 153)),
                index == static_cast<std::size_t>(selected_[0]) ||
                (mode_ == GameMode::Versus &&
                 index == static_cast<std::size_t>(selected_[1])) ? 3.0F : 1.0F);
            drawFighterPortrait(graphics, index, RectF(x + 9.0F, y + 14.0F, 52.0F, 52.0F));
            drawText(graphics, widen(fighter.name), x + 68.0F, y + 7.0F,
                     104.0F, 25.0F, 16.0F, kText, true);
            drawText(graphics, widen(fighter.alias), x + 68.0F, y + 32.0F,
                     104.0F, 20.0F, 8.5F, accent, true);
            drawText(graphics, widen(fighter.archetype), x + 68.0F, y + 53.0F,
                     104.0F, 18.0F, 8.0F, kMuted, false);
        }

        drawPanel(graphics, RectF(80.0F, 655.0F, 1120.0F, 45.0F));
        drawText(graphics, L"P1  " + widen(kFighters[static_cast<std::size_t>(selected_[0])].name),
                 100.0F, 659.0F, 450.0F, 34.0F, 14.0F, kYellow, true);
        if (mode_ == GameMode::Versus) {
            drawText(graphics, L"P2  " + widen(kFighters[static_cast<std::size_t>(selected_[1])].name),
                     570.0F, 659.0F, 430.0F, 34.0F, 14.0F, kCyan, true);
        } else {
            drawText(graphics, L"CPU OPPONENT: AUTO PICK",
                     570.0F, 659.0F, 430.0F, 34.0F, 14.0F, kMuted, true);
        }
        drawText(graphics, L"ENTER  CONTINUE", 980.0F, 659.0F,
                 190.0F, 34.0F, 12.0F, kText, true, StringAlignmentFar);
    }

    void drawArenaSelect(Graphics& graphics) const
    {
        drawText(graphics, L"SELECT THE ARENA", 70.0F, 62.0F,
                 1140.0F, 64.0F, 34.0F, kText, true);
        drawText(graphics, L"LEFT / RIGHT OR [ / ] TO BROWSE    ENTER TO LOCK THE STAGE",
                 72.0F, 126.0F, 1120.0F, 30.0F, 14.0F, kMuted, true);

        for (std::size_t index = 0; index < kArenas.size(); ++index) {
            const int column = static_cast<int>(index % 3);
            const int row = static_cast<int>(index / 3);
            const REAL x = 70.0F + static_cast<REAL>(column) * 380.0F;
            const REAL y = 190.0F + static_cast<REAL>(row) * 150.0F;
            const auto& arena = kArenas[index];
            const bool selected = index == arena_index_;
            const Color accent = selected ? kYellow : Color(255, 104, 128, 153);
            const RectF card(x, y, 360.0F, 132.0F);
            fillGradient(graphics, card,
                Color(255, 25, 35, 49),
                Color(255, 10, 15, 24));
            strokeRound(graphics, card, 15.0F,
                        selected ? kYellow : Color(100, 112, 135, 156),
                        selected ? 3.0F : 1.0F);
            for (int line = 0; line < 5; ++line) {
                Pen skyline(Color(25, accent.GetR(), accent.GetG(), accent.GetB()), 1.0F);
                const REAL sx = x + 18.0F + static_cast<REAL>(line) * 72.0F;
                graphics.DrawLine(&skyline, sx, y + 84.0F,
                                  sx + 36.0F, y + 46.0F + static_cast<REAL>((line % 3) * 9));
            }
            drawText(graphics, widen(arena.name), x + 20.0F, y + 18.0F,
                     320.0F, 37.0F, 23.0F, kText, true);
            drawText(graphics, widen(arena.theme) + L"  /  " +
                     widen(arena.signature_event), x + 20.0F, y + 82.0F,
                     320.0F, 23.0F, 12.0F, accent, true);
        }
        drawText(graphics, L"ENTER  BEGIN THE SERIES", 820.0F, 655.0F,
                 380.0F, 34.0F, 14.0F, kYellow, true, StringAlignmentFar);
    }

    void drawPlanRow(Graphics& graphics, int player, REAL y)
    {
        const std::size_t index = static_cast<std::size_t>(player);
        const bool local = mode_ == GameMode::Versus;
        const auto& fighter = kFighters[static_cast<std::size_t>(selected_[index])];
        drawText(graphics, (player == 0 ? L"P1  " : L"P2  ") + widen(fighter.name),
                 58.0F, y - 36.0F, 450.0F, 27.0F, 18.0F,
                 player == 0 ? kYellow : kCyan, true);
        if (player == 1 && !local)
            drawText(graphics, L"ADAPTIVE CPU PLAN  /  REVEALED AT ROUND START",
                     570.0F, y - 35.0F, 650.0F, 25.0F, 12.0F, kMuted, true);
        else
            drawText(graphics, std::to_wstring(filled_count_[index]) + L" / 8 LOCKED",
                     950.0F, y - 35.0F, 270.0F, 25.0F, 12.0F, kMuted, true,
                     StringAlignmentFar);

        for (std::size_t slot = 0; slot < kCombatCellCount; ++slot) {
            const REAL x = 55.0F + static_cast<REAL>(slot) * 146.0F;
            const bool is_selected = player == active_drafter_ &&
                draft_cursor_[index] == static_cast<int>(slot);
            const bool hidden_cpu = player == 1 && mode_ != GameMode::Versus;
            const bool is_filled = filled_[index][slot] && !hidden_cpu;
            const RectF rect(x, y, 138.0F, 66.0F);
            fillRound(graphics, rect, 10.0F,
                is_filled ? Color(245, 22, 30, 42) : Color(175, 13, 18, 27));
            strokeRound(graphics, rect, 10.0F,
                is_selected ? (player == 0 ? kYellow : kCyan) :
                (is_filled ? Color(105, 122, 145, 165) : Color(60, 90, 105, 122)),
                is_selected ? 2.5F : 1.0F);
            drawText(graphics, std::to_wstring(slot + 1),
                     x + 8.0F, y + 6.0F, 20.0F, 20.0F,
                     10.0F, kMuted, true);
            if (is_filled) {
                const auto action = plans_[index][slot];
                const Color color = actionColor(action);
                fillRound(graphics, RectF(x + 51.0F, y + 16.0F, 36.0F, 32.0F),
                          8.0F, Color(55, color.GetR(), color.GetG(), color.GetB()));
                drawText(graphics, std::wstring(1, actionCode(action)),
                         x + 51.0F, y + 15.0F, 36.0F, 33.0F,
                         21.0F, color, true, StringAlignmentCenter);
                drawText(graphics, actionLabel(action),
                         x + 6.0F, y + 48.0F, 126.0F, 15.0F,
                         9.0F, color, true, StringAlignmentCenter);
            } else {
                drawText(graphics, hidden_cpu ? L"CPU" : L"EMPTY", x + 5.0F, y + 24.0F,
                         128.0F, 24.0F, 11.0F, Color(255, 87, 101, 117),
                         true, StringAlignmentCenter);
            }
        }
    }

    void drawActionButton(Graphics& graphics, REAL x, std::wstring_view label,
                          std::wstring_view hint, const Color& accent) const
    {
        const RectF rect(x, 520.0F, 372.0F, 72.0F);
        fillRound(graphics, rect, 13.0F, Color(235, 22, 29, 42));
        strokeRound(graphics, rect, 13.0F,
                    Color(190, accent.GetR(), accent.GetG(), accent.GetB()), 1.6F);
        drawText(graphics, label, x + 18.0F, 527.0F, 330.0F, 30.0F,
                 20.0F, accent, true);
        drawText(graphics, hint, x + 18.0F, 557.0F, 330.0F, 22.0F,
                 11.0F, kMuted, false);
    }

    void drawPlanner(Graphics& graphics)
    {
        drawText(graphics, L"ROUND " + std::to_wstring(series_.current_round()) +
                 L"  /  PLAN YOUR EIGHT", 58.0F, 52.0F, 1160.0F, 60.0F,
                 31.0F, kText, true);
        drawText(graphics, L"Choose exactly one action in every cell. Once locked, the plan runs automatically.",
                 60.0F, 111.0F, 1150.0F, 28.0F, 13.0F, kMuted, false);

        drawPlanRow(graphics, 0, 260.0F);
        drawPlanRow(graphics, 1, 380.0F);

        drawActionButton(graphics, 54.0F, L"HAND  /  PUNCH",
                         mode_ == GameMode::Versus ? L"Z  (P1)  /  N  (P2)" : L"Z  —  fast close-range strike",
                         kYellow);
        drawActionButton(graphics, 454.0F, L"FOOT  /  KICK",
                         mode_ == GameMode::Versus ? L"X  (P1)  /  M  (P2)" : L"X  —  longer reach, slower recovery",
                         kCyan);
        drawActionButton(graphics, 854.0F, L"GUARD  /  DEFEND",
                         mode_ == GameMode::Versus ? L"C  (P1)  /  ,  (P2)" : L"C  —  block, bait and counter",
                         kViolet);

        if (mode_ == GameMode::Versus) {
            drawText(graphics, active_drafter_ == 0 ? L"ACTIVE PLANNER: P1  /  TAB SWITCHES"
                                                   : L"ACTIVE PLANNER: P2  /  TAB SWITCHES",
                     60.0F, 604.0F, 700.0F, 27.0F, 12.0F,
                     active_drafter_ == 0 ? kYellow : kCyan, true);
        } else {
            drawText(graphics, L"BACKSPACE  UNDO LAST P1 SLOT",
                     60.0F, 604.0F, 500.0F, 27.0F, 12.0F, kMuted, true);
        }

        const bool ready = readyToFight();
        const RectF start(855.0F, 615.0F, 370.0F, 64.0F);
        fillRound(graphics, start, 13.0F,
                  ready ? Color(255, 43, 51, 30) : Color(170, 25, 29, 36));
        strokeRound(graphics, start, 13.0F,
                    ready ? kGreen : Color(90, 105, 119, 132), 1.6F);
        drawText(graphics, ready ? L"ENTER  /  START ROUND" : L"FILL BOTH 8-CELL PLANS",
                 870.0F, 621.0F, 340.0F, 51.0F, 17.0F,
                 ready ? kGreen : kMuted, true, StringAlignmentCenter);
        drawText(graphics, L"Each cell resolves 15 tactical phases at 60 Hz. No live attack buttons.",
                 60.0F, 668.0F, 750.0F, 20.0F, 10.5F, Color(255, 93, 108, 125));
    }

    void drawArena(Graphics& graphics, REAL floor_y) const
    {
        const auto& arena = kArenas[arena_index_];
        const std::wstring theme = widen(arena.theme);
        Color first(255, 18, 39, 58);
        Color second(255, 6, 10, 20);
        if (theme == L"industrial") {
            first = Color(255, 63, 47, 28);
            second = Color(255, 11, 14, 19);
        } else if (theme == L"city" || theme == L"rooftop") {
            first = Color(255, 33, 30, 67);
            second = Color(255, 8, 10, 22);
        } else if (theme == L"arcade") {
            first = Color(255, 19, 54, 75);
            second = Color(255, 10, 8, 27);
        } else if (theme == L"harbor") {
            first = Color(255, 24, 51, 66);
            second = Color(255, 8, 16, 24);
        } else if (theme == L"underground") {
            first = Color(255, 44, 43, 47);
            second = Color(255, 9, 11, 15);
        } else if (theme == L"metro") {
            first = Color(255, 49, 54, 52);
            second = Color(255, 10, 15, 18);
        }

        // Use the same bounded material evaluator as the Linux/X11 renderer.
        cinematic::LightingEnvironment lighting;
        lighting.ambient = theme == L"industrial" || theme == L"underground"
            ? potreby::Color{38, 42, 50} : potreby::Color{72, 82, 96};
        lighting.key_color = theme == L"industrial"
            ? potreby::Color{255, 188, 104} : potreby::Color{138, 184, 218};
        lighting.key_intensity = 0.62F;
        lighting.fog_color = potreby::Color{28, 34, 46};
        lighting.fog_density = 0.0012F;
        lighting.weather_wetness = theme == L"harbor" || theme == L"metro" ? 0.42F : 0.12F;
        const std::array<cinematic::PointLight2D, 2> local_lights{{
            {{270.0F, static_cast<float>(floor_y) - 132.0F},
             {255, 190, 112}, 2.4F, 240.0F},
            {{930.0F, static_cast<float>(floor_y) - 108.0F},
             {74, 178, 222}, 1.8F, 190.0F}
        }};
        const auto shade_stage = [&](Gdiplus::Color source,
                                     cinematic::SurfacePreset preset,
                                     float depth, float elevation) {
            cinematic::SurfaceInput sample;
            sample.world_position = {static_cast<float>(arena_index_) * 127.0F + depth * 31.0F,
                                     elevation * 911.0F};
            sample.depth = depth;
            sample.elevation = elevation;
            sample.seed = 0x504F5452U ^ static_cast<std::uint32_t>(arena_index_);
            const potreby::Color base{source.GetR(), source.GetG(), source.GetB()};
            const auto shaded = cinematic::shade_surface(base, preset, sample,
                lighting, local_lights, cinematic::QualityPreset::High).display_color;
            return Gdiplus::Color(source.GetA(),
                static_cast<BYTE>(std::clamp(shaded.r, 0, 255)),
                static_cast<BYTE>(std::clamp(shaded.g, 0, 255)),
                static_cast<BYTE>(std::clamp(shaded.b, 0, 255)));
        };
        first = shade_stage(first, cinematic::SurfacePreset::Concrete, 0.6F, 0.62F);
        second = shade_stage(second, cinematic::SurfacePreset::Concrete, 4.0F, 0.88F);
        const bool wet_stage = theme == L"harbor" || theme == L"metro" || theme == L"industrial";
        const Gdiplus::Color floor_first = shade_stage(
            Gdiplus::Color(255, 28, 34, 42),
            wet_stage ? cinematic::SurfacePreset::WetAsphalt : cinematic::SurfacePreset::Asphalt,
            9.0F, -0.12F);
        const Gdiplus::Color floor_second = shade_stage(
            Gdiplus::Color(255, 5, 8, 13),
            wet_stage ? cinematic::SurfacePreset::WetAsphalt : cinematic::SurfacePreset::Asphalt,
            15.0F, -0.18F);

        fillGradient(graphics, RectF(0.0F, 0.0F, 1280.0F, floor_y), first, second);
        if (theme == L"industrial" || theme == L"underground" || theme == L"metro") {
            Pen shaft(Gdiplus::Color(22,
                static_cast<BYTE>(std::clamp(lighting.key_color.r, 0, 255)),
                static_cast<BYTE>(std::clamp(lighting.key_color.g, 0, 255)),
                static_cast<BYTE>(std::clamp(lighting.key_color.b, 0, 255))), 7.0F);
            for (int ray = 0; ray < 7; ++ray) {
                const REAL source_x = 125.0F + static_cast<REAL>(ray) * 172.0F;
                graphics.DrawLine(&shaft, source_x, 0.0F,
                    source_x + (source_x - 640.0F) * 0.22F, floor_y);
            }
        }
        for (int i = 0; i < 14; ++i) {
            const REAL x = static_cast<REAL>((i * 107) % 1280);
            const REAL height = 85.0F + static_cast<REAL>((i * 47) % 180);
            const REAL width = 34.0F + static_cast<REAL>((i * 13) % 44);
            fillRound(graphics, RectF(x, floor_y - height - 35.0F,
                          width, height), 3.0F,
                      Color(50, 76, 91, 111));
            for (int window = 0; window < 3; ++window) {
                SolidBrush light(Color(28, 255, 222, 103));
                graphics.FillRectangle(&light, x + 7.0F,
                    floor_y - height + 4.0F + static_cast<REAL>(window) * 22.0F,
                    5.0F, 9.0F);
            }
        }

        Pen horizon(Color(115, 113, 155, 177), 1.4F);
        graphics.DrawLine(&horizon, 0.0F, floor_y - 2.0F, 1280.0F, floor_y - 2.0F);
        fillGradient(graphics, RectF(0.0F, floor_y, 1280.0F, 160.0F),
            floor_first, floor_second);
        for (int i = 0; i < 17; ++i) {
            Pen floorLine(Color(22, 169, 193, 207), 1.0F);
            const REAL y = floor_y + 12.0F + static_cast<REAL>(i) * 9.0F;
            graphics.DrawLine(&floorLine, 0.0F, y, 1280.0F, y);
        }
        for (int i = 0; i <= 12; ++i) {
            Pen perspective(Color(18, 169, 193, 207), 1.0F);
            graphics.DrawLine(&perspective, 640.0F, floor_y,
                static_cast<REAL>(i) * 120.0F, 720.0F);
        }
        // Deterministic surface wear is sampled in world space, not regenerated per frame.
        for (int mark = 0; mark < 34; ++mark) {
            const REAL mark_x = static_cast<REAL>((mark * 173 +
                static_cast<int>(arena_index_) * 41) % kCanvasWidth);
            const REAL mark_y = floor_y + 8.0F +
                static_cast<REAL>((mark * 29 + static_cast<int>(arena_index_) * 13) % 145);
            const auto wear = sample_surface_weathering(
                {mark_x, mark_y},
                0x504F5452U ^ static_cast<std::uint32_t>(
                    static_cast<int>(arena_index_) * 131 + mark));
            if (wear.rust > 0.38F) {
                Pen rust(Color(static_cast<BYTE>(65.0F + wear.rust * 85.0F),
                    static_cast<BYTE>(94.0F + wear.rust * 72.0F),
                    static_cast<BYTE>(42.0F + wear.rust * 26.0F), 20), 1.4F);
                graphics.DrawLine(&rust, mark_x, mark_y,
                    mark_x + 8.0F + wear.rust * 13.0F, mark_y - 2.0F);
            }
            if (wear.scratches > 0.34F) {
                Pen scratch(Color(85, 112, 105, 91), 1.0F);
                graphics.DrawLine(&scratch, mark_x + 2.0F, mark_y + 2.0F,
                                  mark_x + 11.0F, mark_y - 3.0F);
            }
            if (wear.dust > 0.56F) {
                SolidBrush dust(Color(65, 132, 126, 111));
                graphics.FillEllipse(&dust, mark_x + 3.0F, mark_y + 4.0F, 2.0F, 1.5F);
            }
        }
        drawText(graphics, widen(arena.name), 470.0F, 92.0F, 340.0F, 35.0F,
                 14.0F, Color(190, 208, 219, 229), true, StringAlignmentCenter);
    }

    void drawHealthBar(Graphics& graphics, REAL x, REAL y, REAL width,
                       int health, int maximum, const Color& accent,
                       bool from_right) const
    {
        fillRound(graphics, RectF(x, y, width, 18.0F), 8.0F,
                  Color(255, 40, 47, 58));
        const float ratio = maximum > 0
            ? std::clamp(static_cast<float>(health) /
                         static_cast<float>(maximum), 0.0F, 1.0F) : 0.0F;
        const REAL filled_width = width * ratio;
        const REAL fill_x = from_right ? x + width - filled_width : x;
        if (filled_width > 0.0F)
            fillRound(graphics, RectF(fill_x, y, filled_width, 18.0F),
                      8.0F, accent);
    }

    void syncArcadeEvents()
    {
        const auto& combat = series_.combat();
        const auto& one = combat.player_one();
        const auto& two = combat.player_two();
        for (const auto& event : combat.events()) {
            if (event.sequence <= last_arcade_event_sequence_) continue;
            last_arcade_event_sequence_ = event.sequence;
            ArcadePresentationEvent visual{};
            visual.sequence = event.sequence;
            visual.tick = arcade_presentation_.current_tick();
            visual.actor = event.actor;
            visual.facing = event.actor == 0 ? one.facing :
                            event.actor == 1 ? two.facing : 1;
            visual.intensity = static_cast<std::uint16_t>(
                std::clamp(event.damage * 5, 0, 1000));
            visual.combo_length = 0U;
            const bool target_event =
                event.type == CombatEventType::HitConnected ||
                event.type == CombatEventType::CounterConnected ||
                event.type == CombatEventType::AttackBlocked ||
                event.type == CombatEventType::GuardBreak;
            visual.center_x = event.actor == 0
                ? (target_event ? two.x : one.x)
                : event.actor == 1 ? (target_event ? one.x : two.x)
                                   : (one.x + two.x) / 2;
            visual.center_y = 470 - (event.actor == 0 ? two.jump_height :
                                      event.actor == 1 ? one.jump_height : 0);
            bool emit_visual = true;
            if (event.message.find("WALL-SPLAT") != std::string::npos)
                visual.kind = ArcadeEventKind::WallSplat;
            else if (event.type == CombatEventType::CellStarted)
                visual.kind = ArcadeEventKind::CellStart;
            else if (event.type == CombatEventType::AttackStarted)
                visual.kind = ArcadeEventKind::AttackStart;
            else if (event.type == CombatEventType::HitConnected)
                visual.kind = ArcadeEventKind::Impact;
            else if (event.type == CombatEventType::CounterConnected)
                visual.kind = ArcadeEventKind::Counter;
            else if (event.type == CombatEventType::AttackBlocked)
                visual.kind = ArcadeEventKind::Block;
            else if (event.type == CombatEventType::GuardBreak)
                visual.kind = ArcadeEventKind::GuardBreak;
            else if (event.type == CombatEventType::ComboActivated) {
                if (event.message.find("ULTIMATE") != std::string::npos ||
                    event.message.find("DESPERATION") != std::string::npos)
                    visual.kind = ArcadeEventKind::Ultimate;
                else if (event.message.find("SIGNATURE") != std::string::npos)
                    visual.kind = ArcadeEventKind::Signature;
                else
                    visual.kind = ArcadeEventKind::Combo;
            } else if (event.type == CombatEventType::RoundCompleted)
                visual.kind = combat.winner() == 0
                    ? ArcadeEventKind::Victory : ArcadeEventKind::Defeat;
            else
                emit_visual = false;
            if (emit_visual) (void)arcade_presentation_.emit(visual);
        }
    }

    void drawFighter(Graphics& graphics, int player, REAL floor_y)
    {
        const auto& state = player == 0 ? series_.combat().player_one()
                                        : series_.combat().player_two();
        const std::size_t fighter_index = static_cast<std::size_t>(selected_[player]);
        const auto& fighter = kFighters[fighter_index];
        const Color accent = rgb(fighter.accent);
        const REAL scale = 1.18F + motionProfileForFighter(fighter_index).weight * 0.05F;
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
        if (drawAuthoredFighter(
                graphics, player, fighter_index, state, plans_[
                    static_cast<std::size_t>(player)][static_cast<std::size_t>(
                        std::clamp(series_.combat().current_cell(), 0, 7))],
                floor_y, scale, authored_accent)) {
            return;
        }
#endif
        const std::size_t cell = static_cast<std::size_t>(
            std::clamp(series_.combat().current_cell(), 0, 7));
        const CombatAction action = plans_[static_cast<std::size_t>(player)][cell];
        const MotionClip clip = motionClipForCombat(
            state.motion, action, state.attack_side, 0,
            state.special_attack, state.ultimate_attack);
        const std::size_t frame_count = std::max<std::size_t>(
            1U, motionFrameCount(clip));
        const std::size_t frame = static_cast<std::size_t>(
            (presentation_ticks_ / 5u + fighter_index * 3u) % frame_count);
        const FighterMotionPose pose = sampleFighterMotion(
            fighter_index, clip, frame, state.facing);

        const REAL center_x = static_cast<REAL>(state.x);
        const REAL ground_y = floor_y - static_cast<REAL>(state.jump_height);
        const REAL origin_x = center_x + pose.body_lean * 1.2F;
        const REAL origin_y = ground_y - 66.0F + pose.body_bob * scale;

        SolidBrush shadow(Color(115, 0, 0, 0));
        graphics.FillEllipse(&shadow, center_x - 49.0F, floor_y - 10.0F,
                             98.0F, 17.0F);

        const auto point = [&](MotionPoint value) {
            return PointF(origin_x + value.x * scale,
                          origin_y + value.y * scale);
        };
        const PointF shoulder_left(origin_x - 25.0F * scale, origin_y - 35.0F * scale);
        const PointF shoulder_right(origin_x + 25.0F * scale, origin_y - 35.0F * scale);
        const PointF hip_left(origin_x - 17.0F * scale, origin_y + 8.0F * scale);
        const PointF hip_right(origin_x + 17.0F * scale, origin_y + 8.0F * scale);

        const auto drawLimb = [&](PointF start, PointF middle, PointF end,
                                  REAL thickness, const Color& base,
                                  const Color& highlight) {
            Pen outline(Color(255, 5, 8, 13), thickness + 5.0F);
            outline.SetStartCap(LineCapRound);
            outline.SetEndCap(LineCapRound);
            outline.SetLineJoin(LineJoinRound);
            graphics.DrawLine(&outline, start, middle);
            graphics.DrawLine(&outline, middle, end);
            Pen inner(base, thickness);
            inner.SetStartCap(LineCapRound);
            inner.SetEndCap(LineCapRound);
            inner.SetLineJoin(LineJoinRound);
            graphics.DrawLine(&inner, start, middle);
            graphics.DrawLine(&inner, middle, end);
            SolidBrush joint(highlight);
            graphics.FillEllipse(&joint, middle.X - thickness * 0.35F,
                middle.Y - thickness * 0.35F,
                thickness * 0.7F, thickness * 0.7F);
        };

        const auto shade_character = [&](Gdiplus::Color source,
                                          cinematic::SurfacePreset preset) {
            cinematic::SurfaceInput sample;
            sample.world_position = {center_x, floor_y};
            sample.normal = {0.18F, -0.98F};
            sample.view_direction = {0.0F, -1.0F};
            sample.depth = 0.8F;
            sample.elevation = 0.35F;
            sample.seed = 0x46494748U ^ static_cast<std::uint32_t>(
                fighter_index * 131U + static_cast<std::size_t>(player));
            const potreby::Color base{source.GetR(), source.GetG(), source.GetB()};
            const auto shaded = cinematic::shade_surface(base, preset, sample,
                cinematic::LightingEnvironment{
                    potreby::Color{205, 205, 211}, potreby::Color{255, 242, 218},
                    {0.0F, -1.0F}, 0.14F, potreby::Color{24, 30, 42},
                    0.0F, 0.0F, 0.96F, 0.78F, 0.0F
                }, {}, cinematic::QualityPreset::Standard).display_color;
            return Gdiplus::Color(source.GetA(),
                static_cast<BYTE>(std::clamp(shaded.r, 0, 255)),
                static_cast<BYTE>(std::clamp(shaded.g, 0, 255)),
                static_cast<BYTE>(std::clamp(shaded.b, 0, 255)));
        };
        const Color accent = shade_character(authored_accent,
            cinematic::SurfacePreset::PaintedMetal);
        const Color cloth = shade_character(darken(accent, 0.24F),
            cinematic::SurfacePreset::Fabric);
        const Color limb_color = darken(accent, 0.38F);
        const Color neck_color = shade_character(Color(255, 204, 164, 127),
            cinematic::SurfacePreset::Skin);
        const Color skin_color = shade_character(Color(255, 221, 181, 144),
            cinematic::SurfacePreset::Skin);
        drawLimb(hip_left, point(pose.left_knee), point(pose.left_foot),
                 15.0F, Color(255, 29, 35, 47), cloth);
        drawLimb(hip_right, point(pose.right_knee), point(pose.right_foot),
                 15.0F, Color(255, 29, 35, 47), cloth);
        drawLimb(shoulder_left, point(pose.left_elbow), point(pose.left_hand),
                 13.0F, cloth, accent);
        drawLimb(shoulder_right, point(pose.right_elbow), point(pose.right_hand),
                 13.0F, cloth, accent);

        PointF torso_points[6] = {
            PointF(origin_x - 24.0F * scale, origin_y - 49.0F * scale),
            PointF(origin_x + 24.0F * scale, origin_y - 49.0F * scale),
            PointF(origin_x + 30.0F * scale, origin_y + 2.0F * scale),
            PointF(origin_x + 17.0F * scale, origin_y + 23.0F * scale),
            PointF(origin_x - 17.0F * scale, origin_y + 23.0F * scale),
            PointF(origin_x - 30.0F * scale, origin_y + 2.0F * scale)
        };
        GraphicsPath torso;
        torso.AddPolygon(torso_points, 6);
        LinearGradientBrush torso_brush(
            RectF(origin_x - 34.0F * scale, origin_y - 52.0F * scale,
                  68.0F * scale, 78.0F * scale),
            accent, darken(accent, 0.62F), LinearGradientModeHorizontal);
        graphics.FillPath(&torso_brush, &torso);
        Pen torso_outline(Color(255, 5, 8, 13), 3.0F);
        graphics.DrawPath(&torso_outline, &torso);

        Pen belt(Color(255, 227, 231, 236), 4.0F);
        graphics.DrawLine(&belt, origin_x - 16.0F * scale, origin_y + 11.0F * scale,
                          origin_x + 16.0F * scale, origin_y + 11.0F * scale);
        Pen chest(Color(120, 255, 255, 255), 2.0F);
        graphics.DrawLine(&chest, origin_x - 16.0F * scale, origin_y - 36.0F * scale,
                          origin_x + 12.0F * scale, origin_y - 7.0F * scale);

        SolidBrush neck(neck_color);
        graphics.FillRectangle(&neck, origin_x - 8.0F * scale,
                               origin_y - 62.0F * scale,
                               16.0F * scale, 16.0F * scale);
        SolidBrush skin(skin_color);
        graphics.FillEllipse(&skin, origin_x - 17.0F * scale,
                             origin_y - 104.0F * scale,
                             34.0F * scale, 39.0F * scale);
        SolidBrush hair(darken(accent, 0.48F));
        graphics.FillEllipse(&hair, origin_x - 18.0F * scale,
                             origin_y - 108.0F * scale,
                             36.0F * scale, 17.0F * scale);
        SolidBrush eye(Color(255, 20, 24, 31));
        graphics.FillEllipse(&eye,
            origin_x + (state.facing > 0 ? 5.0F : -9.0F) * scale,
            origin_y - 88.0F * scale, 4.0F * scale, 3.0F * scale);

        const auto drawGlove = [&](PointF hand) {
            SolidBrush glove(accent);
            graphics.FillEllipse(&glove, hand.X - 8.0F * scale,
                hand.Y - 8.0F * scale, 16.0F * scale, 16.0F * scale);
            Pen edge(Color(220, 5, 8, 13), 1.5F);
            graphics.DrawEllipse(&edge, hand.X - 8.0F * scale,
                hand.Y - 8.0F * scale, 16.0F * scale, 16.0F * scale);
        };
        drawGlove(point(pose.left_hand));
        drawGlove(point(pose.right_hand));

        if (state.attacking) {
            const REAL direction = state.facing > 0 ? 1.0F : -1.0F;
            Pen streak(Color(145, accent.GetR(), accent.GetG(), accent.GetB()), 4.0F);
            streak.SetStartCap(LineCapRound);
            streak.SetEndCap(LineCapRound);
            const REAL streak_x = center_x + direction * 70.0F;
            graphics.DrawLine(&streak, streak_x, origin_y - 32.0F,
                              streak_x + direction * 48.0F, origin_y - 45.0F);
            graphics.DrawLine(&streak, streak_x, origin_y - 12.0F,
                              streak_x + direction * 38.0F, origin_y - 2.0F);
        }

        drawText(graphics, widen(fighter.name),
                 center_x - 80.0F, floor_y + 9.0F, 160.0F, 22.0F,
                 12.0F, accent, true, StringAlignmentCenter);
    }

    void drawCombatInspector(Graphics& graphics, REAL floor_y)
    {
        const CombatDebugSnapshot snapshot = series_.combat().debug_snapshot();
        Pen hitbox_pen(Color(245, 255, 86, 78), 2.0F);
        Pen hurtbox_pen(Color(240, 68, 213, 238), 1.5F);
        Pen pushbox_pen(Color(235, 255, 214, 0), 1.0F);

        const auto draw_box = [&](const CombatDebugRect& box, Pen& pen) {
            if (box.right <= box.left || box.top <= box.bottom) return;
            const REAL x = static_cast<REAL>(box.left);
            const REAL y = floor_y - static_cast<REAL>(box.top);
            const REAL width = static_cast<REAL>(box.right - box.left);
            const REAL height = static_cast<REAL>(box.top - box.bottom);
            graphics.DrawRectangle(&pen, RectF(x, y, width, height));
        };

        for (const auto& fighter : snapshot.fighters) {
            draw_box(fighter.pushbox, pushbox_pen);
            for (const auto& hurtbox : fighter.hurtboxes)
                draw_box(hurtbox, hurtbox_pen);
            if (fighter.hitbox_active) draw_box(fighter.hitbox, hitbox_pen);
        }

        drawPanel(graphics, RectF(28.0F, 150.0F, 620.0F, 112.0F));
        strokeRound(graphics, RectF(28.0F, 150.0F, 620.0F, 112.0F),
                    8.0F, kYellow, 1.0F);
        drawText(graphics, L"COMBAT INSPECTOR  /  F3 TO HIDE",
                 46.0F, 158.0F, 580.0F, 20.0F, 12.0F, kYellow, true);
        drawText(graphics, L"TICK " + std::to_wstring(snapshot.authoritative_tick) +
                 L"    CELL " + std::to_wstring(snapshot.cell_index + 1) + L" / 8" +
                 L"    PROC " + std::to_wstring(snapshot.procedure_index + 1) +
                 L" / " + std::to_wstring(snapshot.procedures_per_cell) +
                 L"    HITSTOP " + std::to_wstring(snapshot.hitstop_ticks),
                 46.0F, 180.0F, 580.0F, 20.0F, 10.0F, kMuted, true);

        const auto phase_label = [](CombatAttackPhase phase) -> const wchar_t* {
            switch (phase) {
            case CombatAttackPhase::Startup: return L"STARTUP";
            case CombatAttackPhase::Active: return L"ACTIVE";
            case CombatAttackPhase::Recovery: return L"RECOVERY";
            case CombatAttackPhase::None: return L"NEUTRAL";
            }
            return L"UNKNOWN";
        };
        const auto& first = snapshot.fighters[0];
        const auto& second = snapshot.fighters[1];
        const auto fighter_line = [&](const wchar_t* label,
                                      const CombatDebugFighter& fighter) {
            std::wstring value = std::wstring(label) + L"  " + widen(fighter.name) +
                L"   " + actionLabel(fighter.selected_action) +
                L" / " + phase_label(fighter.attack_phase) +
                L"   T+" + std::to_wstring(std::max(0, fighter.attack_elapsed_ticks)) +
                L"   HP " + std::to_wstring(fighter.health) +
                L"/" + std::to_wstring(fighter.max_health);
            if (fighter.hit_applied) value += L"   HIT CONFIRMED";
            if (!fighter.combo_name.empty())
                value += L"   " + widen(fighter.combo_name);
            return value;
        };
        drawText(graphics, fighter_line(L"P1", first),
                 46.0F, 202.0F, 580.0F, 20.0F, 10.0F, kText, true);
        drawText(graphics, fighter_line(L"P2", second),
                 46.0F, 224.0F, 580.0F, 20.0F, 10.0F, kText, true);
        drawText(graphics, L"HITBOX   /   HEAD-TORSO-LEGS HURTBOXES   /   PUSHBOX",
                 46.0F, 244.0F, 580.0F, 14.0F, 8.0F, kMuted, true);
    }

    void drawFight(Graphics& graphics)
    {
        const auto& effects = arcade_presentation_.frame();
        const GraphicsState world_state = graphics.Save();
        Matrix camera(
            effects.camera_zoom, 0.0F, 0.0F, effects.camera_zoom,
            (1.0F - effects.camera_zoom) * 640.0F + effects.camera_offset_x,
            (1.0F - effects.camera_zoom) * 562.0F + effects.camera_offset_y);
        graphics.MultiplyTransform(&camera);
        drawArena(graphics, 562.0F);
        drawArcadeAfterimages(graphics, effects);
        const auto& p1 = series_.combat().player_one();
        const auto& p2 = series_.combat().player_two();
        const auto& f1 = kFighters[static_cast<std::size_t>(selected_[0])];
        const auto& f2 = kFighters[static_cast<std::size_t>(selected_[1])];
        const REAL floor_y = 562.0F;
        drawFighter(graphics, 0, floor_y);
        drawFighter(graphics, 1, floor_y);
        drawArcadePostFx(graphics, effects);
        graphics.Restore(world_state);

        drawPanel(graphics, RectF(36.0F, 32.0F, 540.0F, 88.0F));
        drawPanel(graphics, RectF(704.0F, 32.0F, 540.0F, 88.0F));
        drawFighterPortrait(graphics, static_cast<std::size_t>(selected_[0]),
                            RectF(52.0F, 51.0F, 48.0F, 48.0F));
        drawFighterPortrait(graphics, static_cast<std::size_t>(selected_[1]),
                            RectF(1180.0F, 51.0F, 48.0F, 48.0F));
        drawText(graphics, widen(f1.name), 110.0F, 38.0F, 440.0F, 26.0F,
                 20.0F, kYellow, true);
        drawText(graphics, widen(f2.name), 720.0F, 38.0F, 450.0F, 26.0F,
                 20.0F, kCyan, true, StringAlignmentFar);
        drawHealthBar(graphics, 110.0F, 78.0F, 440.0F, p1.health,
                      f1.max_health, kYellow, false);
        drawHealthBar(graphics, 720.0F, 78.0F, 450.0F, p2.health,
                      f2.max_health, kCyan, true);
        const REAL p1_guard = static_cast<REAL>(std::clamp(
            p1.guard_pressure, 0, p1.guard_pressure_limit)) /
            static_cast<REAL>(std::max(1, p1.guard_pressure_limit));
        const REAL p2_guard = static_cast<REAL>(std::clamp(
            p2.guard_pressure, 0, p2.guard_pressure_limit)) /
            static_cast<REAL>(std::max(1, p2.guard_pressure_limit));
        fillRound(graphics, RectF(110.0F, 103.0F, 440.0F, 4.0F), 2.0F,
                  Color(255, 44, 49, 58));
        fillRound(graphics, RectF(110.0F, 103.0F, 440.0F * p1_guard, 4.0F),
                  2.0F, kYellow);
        fillRound(graphics, RectF(720.0F, 103.0F, 450.0F, 4.0F), 2.0F,
                  Color(255, 44, 49, 58));
        fillRound(graphics, RectF(720.0F + 450.0F * (1.0F - p2_guard),
                                  103.0F, 450.0F * p2_guard, 4.0F),
                  2.0F, kCyan);
        drawText(graphics, L"GUARD PRESSURE", 110.0F, 106.0F, 160.0F,
                 11.0F, 8.0F, kMuted, true);
        drawText(graphics, L"GUARD PRESSURE", 1010.0F, 106.0F, 160.0F,
                 11.0F, 8.0F, kMuted, true, StringAlignmentFar);

        drawPanel(graphics, RectF(586.0F, 34.0F, 108.0F, 84.0F));
        drawText(graphics, L"ROUND", 594.0F, 39.0F, 92.0F, 20.0F,
                 10.0F, kMuted, true, StringAlignmentCenter);
        drawText(graphics, std::to_wstring(series_.current_round()) + L" / 3",
                 594.0F, 61.0F, 92.0F, 36.0F, 20.0F, kText, true,
                 StringAlignmentCenter);

        const REAL floor_y = 562.0F;
        drawSecondaryTrail(graphics, 0U);
        drawSecondaryTrail(graphics, 1U);
        drawFighter(graphics, 0, floor_y);
        drawFighter(graphics, 1, floor_y);
        if (show_combat_debug_) drawCombatInspector(graphics, floor_y);

        const int cell = std::clamp(series_.combat().current_cell(), 0, 7);
        const int duration = std::max(1, series_.combat().current_cell_duration_ticks());
        const int elapsed = series_.combat().current_cell_elapsed_ticks();
        const float ratio = std::clamp(static_cast<float>(elapsed) /
            static_cast<float>(duration), 0.0F, 1.0F);
        drawPanel(graphics, RectF(56.0F, 620.0F, 1168.0F, 76.0F));
        drawText(graphics, L"CELL " + std::to_wstring(cell + 1) +
                 L" / 8     PROCEDURE " +
                 std::to_wstring(std::max(0, series_.combat().current_procedure()) + 1) +
                 L" / 15",
                 76.0F, 625.0F, 520.0F, 26.0F, 15.0F, kText, true);
        drawText(graphics, L"P1 " +
                 actionLabel(plans_[0][static_cast<std::size_t>(cell)]) +
                 L"     VS     P2 " +
                 actionLabel(plans_[1][static_cast<std::size_t>(cell)]),
                 650.0F, 625.0F, 540.0F, 26.0F, 13.0F,
                 kMuted, true, StringAlignmentFar);
        fillRound(graphics, RectF(76.0F, 663.0F, 1124.0F, 8.0F),
                  4.0F, Color(255, 45, 52, 64));
        if (ratio > 0.0F)
            fillRound(graphics, RectF(76.0F, 663.0F, 1124.0F * ratio, 8.0F),
                      4.0F, kYellow);

        if (const CombatEvent* event = series_.combat().latest_event()) {
            const std::wstring message = widen(event->message);
            drawText(graphics, message, 250.0F, 142.0F, 780.0F, 30.0F,
                     12.0F, Color(230, 236, 244, 249), true,
                     StringAlignmentCenter);
        }
        if (paused_) {
            fillRound(graphics, RectF(420.0F, 270.0F, 440.0F, 160.0F),
                      20.0F, Color(240, 8, 12, 20));
            strokeRound(graphics, RectF(420.0F, 270.0F, 440.0F, 160.0F),
                        20.0F, kYellow, 2.0F);
            drawText(graphics, L"PAUSED", 450.0F, 292.0F, 380.0F, 58.0F,
                     38.0F, kText, true, StringAlignmentCenter);
            drawText(graphics, L"ENTER OR ESC  /  RESUME",
                     450.0F, 356.0F, 380.0F, 35.0F, 13.0F, kYellow, true,
                     StringAlignmentCenter);
        }
    }

    void drawSeriesScore(Graphics& graphics, REAL y) const
    {
        for (int player = 0; player < 2; ++player) {
            const Color accent = player == 0 ? kYellow : kCyan;
            const REAL start = player == 0 ? 500.0F : 670.0F;
            for (int round = 0; round < 2; ++round) {
                const REAL x = start + static_cast<REAL>(round) * 38.0F;
                const bool won = series_.wins(player) > round;
                SolidBrush brush(won ? accent : Color(110, 68, 81, 98));
                graphics.FillEllipse(&brush, x, y, 25.0F, 25.0F);
            }
        }
    }

    void drawRoundResult(Graphics& graphics) const
    {
        const int winner = series_.last_round_winner();
        const std::wstring title = winner < 0 ? L"ROUND DRAW" :
            (winner == 0 ? L"PLAYER ONE TAKES THE ROUND" :
                           L"PLAYER TWO TAKES THE ROUND");
        drawPanel(graphics, RectF(190.0F, 160.0F, 900.0F, 420.0F));
        drawText(graphics, L"ROUND " + std::to_wstring(series_.rounds_played()) +
                 L" COMPLETE", 250.0F, 197.0F, 780.0F, 45.0F,
                 18.0F, kMuted, true, StringAlignmentCenter);
        drawText(graphics, title, 250.0F, 258.0F, 780.0F, 86.0F,
                 35.0F, winner == 0 ? kYellow : (winner == 1 ? kCyan : kText),
                 true, StringAlignmentCenter);
        drawSeriesScore(graphics, 382.0F);
        drawText(graphics, L"P1  " + std::to_wstring(series_.wins(0)) +
                 L"         —         P2  " + std::to_wstring(series_.wins(1)),
                 330.0F, 427.0F, 620.0F, 40.0F, 20.0F, kText, true,
                 StringAlignmentCenter);
        drawText(graphics, L"ENTER  /  PLAN THE NEXT ROUND",
                 280.0F, 505.0F, 720.0F, 38.0F, 15.0F, kYellow, true,
                 StringAlignmentCenter);
    }

    void drawMatchResult(Graphics& graphics) const
    {
        const int winner = series_.winner();
        const std::wstring title = winner < 0 ? L"THE SERIES IS A DRAW" :
            (winner == 0 ? L"PLAYER ONE IS THE CHAMPION" :
                           L"PLAYER TWO IS THE CHAMPION");
        drawPanel(graphics, RectF(170.0F, 130.0F, 940.0F, 470.0F));
        drawText(graphics, L"BEST OF THREE  /  FINAL RESULT",
                 240.0F, 166.0F, 800.0F, 40.0F, 16.0F, kMuted, true,
                 StringAlignmentCenter);
        drawText(graphics, title, 230.0F, 232.0F, 820.0F, 90.0F,
                 36.0F, winner == 0 ? kYellow : (winner == 1 ? kCyan : kText),
                 true, StringAlignmentCenter);
        drawSeriesScore(graphics, 360.0F);
        drawText(graphics, L"P1  " + std::to_wstring(series_.wins(0)) +
                 L"         —         P2  " + std::to_wstring(series_.wins(1)),
                 330.0F, 406.0F, 620.0F, 42.0F, 22.0F, kText, true,
                 StringAlignmentCenter);
        drawText(graphics, L"R  /  REMATCH          ENTER  /  MAIN MENU",
                 260.0F, 504.0F, 760.0F, 38.0F, 14.0F, kYellow, true,
                 StringAlignmentCenter);
    }
};

LRESULT CALLBACK windowProcedure(HWND hwnd, UINT message,
                                 WPARAM wparam, LPARAM lparam)
{
    GameApp* app = reinterpret_cast<GameApp*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        app = static_cast<GameApp*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(app));
        return TRUE;
    }

    switch (message) {
    case WM_CREATE:
        if (app) {
            app->initialize(hwnd);
            SetTimer(hwnd, kTimerId, kTimerIntervalMs, nullptr);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_TIMER:
        if (app && wparam == kTimerId) {
            app->onTimer();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (app) app->onKey(wparam);
        return 0;
    case WM_LBUTTONUP:
        if (app) {
            RECT client{};
            GetClientRect(hwnd, &client);
            const float width = static_cast<float>(client.right - client.left);
            const float height = static_cast<float>(client.bottom - client.top);
            const float scale = std::min(width / static_cast<float>(kCanvasWidth),
                                         height / static_cast<float>(kCanvasHeight));
            const float offset_x = (width - static_cast<float>(kCanvasWidth) * scale) * 0.5F;
            const float offset_y = (height - static_cast<float>(kCanvasHeight) * scale) * 0.5F;
            const float x = (static_cast<float>(GET_X_LPARAM(lparam)) - offset_x) / scale;
            const float y = (static_cast<float>(GET_Y_LPARAM(lparam)) - offset_y) / scale;
            app->onMouse(x, y);
        }
        return 0;
    case WM_PAINT:
        if (app) {
            PAINTSTRUCT paint{};
            HDC hdc = BeginPaint(hwnd, &paint);
            app->paint(hdc);
            EndPaint(hwnd, &paint);
            return 0;
        }
        break;
    case WM_DESTROY:
        KillTimer(hwnd, kTimerId);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int runSelfTest()
{
    ProceduralCombatConfig config{};
    config.player_one = {"P1", 1000, 70, 82, 7, 100};
    config.player_two = {"P2", 1000, 70, 82, 7, 100};
    config.player_one_start_x = 380;
    config.player_two_start_x = 900;
    config.min_cell_seconds = 5;
    config.max_cell_seconds = 5;

    ProceduralCombat::Plan plan{};
    plan.fill(CombatAction::Guard);
    MatchSeries match;
    match.begin(config);
    match.start_round(plan, plan);
    match.step_ticks(2400);
    if (match.phase() != MatchPhase::RoundResult ||
        match.rounds_played() != 1 ||
        !validateMotionLibrary()) return 1;
    return 0;
}

int runWindow(HINSTANCE instance, int show_command)
{
    GdiplusStartupInput startup_input;
    ULONG_PTR gdiplus_token = 0;
    if (GdiplusStartup(&gdiplus_token, &startup_input, nullptr) != Ok)
        return 2;

    const wchar_t* class_name = L"PotrebyWindowsNativeWindow";
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    window_class.lpfnWndProc = windowProcedure;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    window_class.hbrBackground = nullptr;
    window_class.lpszClassName = class_name;

    if (!RegisterClassExW(&window_class)) {
        GdiplusShutdown(gdiplus_token);
        return 3;
    }

    RECT bounds{0, 0, kCanvasWidth, kCanvasHeight};
    AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;
    const int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;

    GameApp app;
    HWND window = CreateWindowExW(
        0, class_name, L"Potreby — Procedural 2D Arcade Fighter",
        WS_OVERLAPPEDWINDOW, x, y, width, height,
        nullptr, nullptr, instance, &app);
    if (!window) {
        GdiplusShutdown(gdiplus_token);
        return 4;
    }

    ShowWindow(window, show_command);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    app.releaseGraphicsResources();
    GdiplusShutdown(gdiplus_token);
    return static_cast<int>(message.wParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command)
{
    int argument_count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &argument_count);
#ifdef POTREBY_ENABLE_VISUAL_MODULES
    std::wstring visual_dll_path;
    std::string visual_sha256;
    bool visual_options_invalid = false;
    potreby::PresentationModule visual_module;
#endif
    if (arguments) {
        for (int i = 1; i < argument_count; ++i) {
            const std::wstring_view argument(arguments[i]);
            if (argument == L"--self-test") {
                LocalFree(arguments);
                return runSelfTest();
            }
            if (argument == L"--version") {
                MessageBoxW(nullptr, L"Potreby Windows 0.5.0",
                            L"Potreby", MB_OK | MB_ICONINFORMATION);
                LocalFree(arguments);
                return 0;
            }
            if (argument == L"--help") {
                MessageBoxW(nullptr,
                    L"Potreby Windows\\n\\n1: Arcade\\n2: Local Versus\\n3: Training\\n"
                    L"Plan eight Hand / Foot / Guard cells before each round.\\n"
                    L"Esc pauses combat. Enter confirms menus and round plans."
#ifdef POTREBY_ENABLE_VISUAL_MODULES
                    L"\\nOptional visuals: --visual-dll PATH --visual-sha256 LOWERCASE_SHA256"
#endif
                    ,
                    L"Potreby Help", MB_OK | MB_ICONINFORMATION);
                LocalFree(arguments);
                return 0;
            }
#ifdef POTREBY_ENABLE_VISUAL_MODULES
            if (argument == L"--visual-dll") {
                if (i + 1 < argument_count) visual_dll_path = arguments[++i];
                else visual_options_invalid = true;
            } else if (argument == L"--visual-sha256") {
                if (i + 1 < argument_count) {
                    const std::wstring_view value(arguments[++i]);
                    visual_sha256.clear();
                    for (const wchar_t character : value) {
                        if (character < 0 || character > 0x7f) {
                            visual_options_invalid = true;
                            break;
                        }
                        visual_sha256.push_back(static_cast<char>(character));
                    }
                } else {
                    visual_options_invalid = true;
                }
            }
#endif
        }
        LocalFree(arguments);
    }
#ifdef POTREBY_ENABLE_VISUAL_MODULES
    if (visual_options_invalid
        || (visual_dll_path.empty() != visual_sha256.empty())) {
        MessageBoxW(nullptr,
            L"Both --visual-dll PATH and --visual-sha256 LOWERCASE_SHA256 are required.",
            L"Potreby Presentation DLL", MB_OK | MB_ICONERROR);
        return 5;
    }
    if (!visual_dll_path.empty()) {
        std::string error;
        if (!visual_module.load(std::filesystem::path(visual_dll_path), visual_sha256, &error)) {
            const std::wstring message(error.begin(), error.end());
            MessageBoxW(nullptr, message.c_str(),
                L"Potreby Presentation DLL", MB_OK | MB_ICONERROR);
            return 6;
        }
        if (const auto* profile = visual_module.profile()) {
            kYellow = Color(255, profile->accentRgb[0], profile->accentRgb[1],
                            profile->accentRgb[2]);
            kRed = Color(255, profile->impactRgb[0], profile->impactRgb[1],
                         profile->impactRgb[2]);
        }
    }
#endif
    return runWindow(instance, show_command);
}
