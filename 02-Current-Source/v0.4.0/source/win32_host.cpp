// Potreby Windows host — native Win32/GDI presentation for the shared deterministic combat core.
// Gameplay remains the same eight-cell / three-action plan resolved by ProceduralCombat at 60 Hz.
#define NOMINMAX
#include <windows.h>

#include "fighter_motion.hpp"
#include "match_series.hpp"
#include "procedural_combat.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <utility>

namespace {
using namespace potreby;
using Clock = std::chrono::steady_clock;

constexpr int kCanvasWidth = 1280;
constexpr int kCanvasHeight = 720;
constexpr UINT_PTR kFrameTimer = 1;
constexpr UINT kTimerIntervalMs = 16;

enum class Scene { Title, Select, Plan, Fight, Result };
enum class PlayMode { Arcade, Versus, Training };

struct FighterInfo {
    const char* name;
    const char* alias;
    int hp;
    int hand;
    int foot;
    int speed;
    int guard;
    COLORREF accent;
};

constexpr std::array<FighterInfo, 29> kFighters{{
    {"VAYN", "THE YELLOW STANDARD", 1000, 68, 82, 7, 100, RGB(255,230,0)},
    {"MORVA", "THE VIOLET SHIFT", 960, 62, 85, 8, 98, RGB(177,145,255)},
    {"KAIRO", "THE GLASS CANNON", 940, 74, 67, 7, 92, RGB(94,165,230)},
    {"VYRA", "THE BLUE GUARD", 980, 66, 78, 8, 95, RGB(80,170,255)},
    {"RUNE", "THE IRON PROTOCOL", 1080, 78, 70, 4, 110, RGB(255,220,44)},
    {"BRIX", "THE GOLDEN GRIN", 1030, 75, 72, 5, 102, RGB(255,181,64)},
    {"SHADE", "THE BLACK VEIL", 930, 70, 83, 8, 86, RGB(177,145,255)},
    {"KREO", "THE NIGHT SKETCH", 1010, 80, 62, 5, 108, RGB(210,220,248)},
    {"VEXA", "THE CLEAN ANSWER", 970, 73, 79, 7, 105, RGB(255,211,75)},
    {"LYRA", "THE SIDEWIND", 945, 60, 82, 9, 88, RGB(221,194,136)},
    {"MARZ", "THE RED CIRCUIT", 950, 78, 68, 7, 92, RGB(245,129,79)},
    {"NYX", "THE SILENT EDGE", 980, 71, 84, 8, 94, RGB(187,180,205)},
    {"BORO", "THE LAST SIP", 1080, 82, 66, 4, 108, RGB(255,230,0)},
    {"MAKO", "THE PINK MIRAGE", 930, 76, 78, 9, 88, RGB(244,80,188)},
    {"GRIP", "THE IRON GRAPPLER", 1060, 82, 78, 6, 101, RGB(232,73,55)},
    {"DUKA", "THE QUICK WING", 950, 64, 84, 9, 91, RGB(255,202,48)},
    {"KLO", "THE TACTICAL MIND", 970, 76, 70, 6, 104, RGB(191,151,95)},
    {"ILIX", "THE BLUE VECTOR", 955, 70, 87, 9, 90, RGB(91,169,235)},
    {"HELIX", "THE STEEL WALL", 1130, 86, 72, 3, 118, RGB(230,190,74)},
    {"BRUT", "THE BIG IMPACT", 1100, 88, 68, 4, 106, RGB(244,164,55)},
    {"VANTA", "THE VIOLET HUNT", 930, 73, 86, 9, 89, RGB(179,111,231)},
    {"NULL", "THE QUIET END", 1010, 66, 77, 5, 120, RGB(177,184,194)},
    {"SAINT", "THE GOLDEN FORM", 975, 76, 80, 8, 97, RGB(200,184,112)},
    {"FRAY", "THE BREAKING POINT", 940, 67, 84, 9, 90, RGB(224,123,154)},
    {"LUX", "THE CIRCUIT SPARK", 960, 79, 74, 8, 94, RGB(88,193,191)},
    {"KLYRA", "THE PURPLE THREAD", 955, 72, 86, 7, 98, RGB(172,132,218)},
    {"TORQ", "THE WORKSHOP BRUTE", 1090, 84, 71, 4, 110, RGB(225,190,74)},
    {"RIOT", "THE PINK RIOT", 935, 81, 76, 9, 88, RGB(232,91,166)},
    {"OXIDE", "THE TOXIC VEIL", 985, 74, 82, 6, 104, RGB(119,177,92)}
}};

struct ArenaInfo {
    const char* name;
    COLORREF sky;
    COLORREF floor;
    COLORREF glow;
};
constexpr std::array<ArenaInfo, 9> kArenas{{
    {"FACTORY YARD", RGB(18,22,28), RGB(28,32,38), RGB(255,230,0)},
    {"NIGHT BRIDGE", RGB(18,24,40), RGB(28,34,52), RGB(177,145,255)},
    {"ARCADE HALL", RGB(12,28,32), RGB(22,42,46), RGB(65,225,224)},
    {"HARBOR CRANE", RGB(30,38,46), RGB(48,47,48), RGB(255,185,92)},
    {"UNDERGROUND RING", RGB(26,24,29), RGB(40,36,42), RGB(240,240,232)},
    {"TOWER ROOFTOP", RGB(27,32,48), RGB(38,43,60), RGB(255,230,0)},
    {"NEON DOCK", RGB(15,25,36), RGB(27,39,54), RGB(90,170,255)},
    {"16-BIT ROOFTOP", RGB(26,21,43), RGB(42,33,63), RGB(177,145,255)},
    {"METRO DEPOT", RGB(21,27,33), RGB(34,40,46), RGB(255,230,0)}
}};

constexpr COLORREF kPanel = RGB(20,25,32);
constexpr COLORREF kPanelRaised = RGB(31,39,49);
constexpr COLORREF kPaper = RGB(244,244,236);
constexpr COLORREF kMuted = RGB(166,177,190);
constexpr COLORREF kYellow = RGB(255,199,20);
constexpr COLORREF kRed = RGB(220,62,54);
constexpr COLORREF kGreen = RGB(127,199,136);

const char* action_code(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return "P";
    case CombatAction::Foot: return "K";
    case CombatAction::Guard: return "G";
    }
    return "?";
}

COLORREF blend(COLORREF first, COLORREF second, int amount) noexcept
{
    amount = std::clamp(amount, 0, 100);
    const auto channel = [amount](int a, int b) {
        return static_cast<BYTE>((a * (100 - amount) + b * amount) / 100);
    };
    return RGB(channel(GetRValue(first), GetRValue(second)),
               channel(GetGValue(first), GetGValue(second)),
               channel(GetBValue(first), GetBValue(second)));
}

class WindowsGame {
public:
    ~WindowsGame()
    {
        for (const auto& entry : fonts_) {
            DeleteObject(reinterpret_cast<HGDIOBJ>(entry.second));
        }
        if (back_dc_) {
            if (old_bitmap_) SelectObject(back_dc_, reinterpret_cast<HGDIOBJ>(old_bitmap_));
            if (back_bitmap_) DeleteObject(reinterpret_cast<HGDIOBJ>(back_bitmap_));
            DeleteDC(back_dc_);
        }
    }

    int run(HINSTANCE instance)
    {
        instance_ = instance;
        load_profile();

        WNDCLASSEXW window_class{};
        window_class.cbSize = sizeof(window_class);
        window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        window_class.lpfnWndProc = &WindowsGame::window_proc;
        window_class.hInstance = instance_;
        window_class.hCursor = LoadCursorW(
            nullptr, reinterpret_cast<LPCWSTR>(static_cast<ULONG_PTR>(32512)));
        window_class.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        window_class.lpszClassName = L"PotrebyNativeWindow";
        if (!RegisterClassExW(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return 1;
        }

        RECT outer{0, 0, kCanvasWidth, kCanvasHeight};
        AdjustWindowRect(&outer, WS_OVERLAPPEDWINDOW, FALSE);
        window_ = CreateWindowExW(
            WS_EX_APPWINDOW, window_class.lpszClassName, L"Potreby - Tactical Arcade Fighting",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
            outer.right - outer.left, outer.bottom - outer.top,
            nullptr, nullptr, instance_, this);
        if (!window_) return 2;

        initialize_backbuffer();
        ShowWindow(window_, SW_SHOW);
        UpdateWindow(window_);
        SetTimer(window_, kFrameTimer, kTimerIntervalMs, nullptr);
        render();

        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        return static_cast<int>(message.wParam);
    }

private:
    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HDC back_dc_ = nullptr;
    HBITMAP back_bitmap_ = nullptr;
    HBITMAP old_bitmap_ = nullptr;
    std::map<std::pair<int, bool>, HFONT> fonts_;

    Scene scene_ = Scene::Title;
    PlayMode mode_ = PlayMode::Arcade;
    int fighter_one_ = 0;
    int fighter_two_ = 1;
    int arena_ = 0;
    bool paused_ = false;
    int wins_ = 0;
    int losses_ = 0;

    std::array<ProceduralCombat::Plan, 2> plans_{};
    std::array<int, 2> plan_size_{0, 0};
    ProceduralCombat combat_;
    MatchSeries series_;
    std::uint32_t seed_ = 0x50545242u;
    std::mt19937 random_{seed_};
    Clock::time_point previous_frame_ = Clock::now();
    std::uint64_t presentation_tick_ = 0;
    std::string last_event_ = "LOCK EIGHT ACTIONS. WATCH THE FIGHT.";
    int impact_flash_ = 0;

    std::filesystem::path profile_path_;

    static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
    {
        WindowsGame* game = reinterpret_cast<WindowsGame*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            game = static_cast<WindowsGame*>(create->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(game));
            game->window_ = hwnd;
        }
        if (game) return game->handle_message(message, wparam, lparam);
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

    LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam)
    {
        switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_TIMER:
            if (wparam == kFrameTimer) {
                update();
                render();
                InvalidateRect(window_, nullptr, FALSE);
            }
            return 0;
        case WM_KEYDOWN:
            if ((lparam & (1LL << 30)) == 0) handle_key(wparam);
            return 0;
        case WM_PAINT:
            paint();
            return 0;
        case WM_DESTROY:
            KillTimer(window_, kFrameTimer);
            save_profile();
            PostQuitMessage(0);
            return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
            info->ptMinTrackSize.x = 960;
            info->ptMinTrackSize.y = 600;
            return 0;
        }
        default:
            return DefWindowProcW(window_, message, wparam, lparam);
        }
    }

    void initialize_backbuffer()
    {
        HDC window_dc = GetDC(window_);
        back_dc_ = CreateCompatibleDC(window_dc);
        back_bitmap_ = CreateCompatibleBitmap(window_dc, kCanvasWidth, kCanvasHeight);
        old_bitmap_ = reinterpret_cast<HBITMAP>(
            SelectObject(back_dc_, reinterpret_cast<HGDIOBJ>(back_bitmap_)));
        ReleaseDC(window_, window_dc);
    }

    HFONT font(int height, bool bold = false)
    {
        const auto key = std::make_pair(height, bold);
        const auto found = fonts_.find(key);
        if (found != fonts_.end()) return found->second;
        HFONT created = CreateFontA(-height, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL,
            FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            "Segoe UI");
        fonts_.emplace(key, created);
        return created;
    }

    void text(HDC dc, int x, int y, const std::string& value,
              COLORREF color = kPaper, int size = 16, bool bold = false)
    {
        const HFONT selected = font(size, bold);
        const HGDIOBJ old = SelectObject(dc, reinterpret_cast<HGDIOBJ>(selected));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        TextOutA(dc, x, y, value.c_str(), static_cast<int>(value.size()));
        SelectObject(dc, old);
    }

    void centered(HDC dc, int y, const std::string& value,
                  COLORREF color = kPaper, int size = 16, bool bold = false)
    {
        const HFONT selected = font(size, bold);
        const HGDIOBJ old = SelectObject(dc, reinterpret_cast<HGDIOBJ>(selected));
        SIZE extent{};
        GetTextExtentPoint32A(dc, value.c_str(), static_cast<int>(value.size()), &extent);
        SelectObject(dc, old);
        text(dc, (kCanvasWidth - extent.cx) / 2, y, value, color, size, bold);
    }

    void fill(HDC dc, int x, int y, int width, int height, COLORREF color)
    {
        RECT area{x, y, x + width, y + height};
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &area, brush);
        DeleteObject(reinterpret_cast<HGDIOBJ>(brush));
    }

    void outline(HDC dc, int x, int y, int width, int height,
                 COLORREF color, int pen_width = 1)
    {
        HPEN pen = CreatePen(PS_SOLID, pen_width, color);
        const HGDIOBJ old_pen = SelectObject(dc, reinterpret_cast<HGDIOBJ>(pen));
        const HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, x, y, x + width, y + height);
        SelectObject(dc, old_brush);
        SelectObject(dc, old_pen);
        DeleteObject(reinterpret_cast<HGDIOBJ>(pen));
    }

    void stroke(HDC dc, int x1, int y1, int x2, int y2,
                COLORREF color, int width = 2)
    {
        HPEN pen = CreatePen(PS_SOLID, width, color);
        const HGDIOBJ old = SelectObject(dc, reinterpret_cast<HGDIOBJ>(pen));
        MoveToEx(dc, x1, y1, nullptr);
        LineTo(dc, x2, y2);
        SelectObject(dc, old);
        DeleteObject(reinterpret_cast<HGDIOBJ>(pen));
    }

    void disk(HDC dc, int x, int y, int radius, COLORREF color)
    {
        HBRUSH brush = CreateSolidBrush(color);
        const HGDIOBJ old = SelectObject(dc, reinterpret_cast<HGDIOBJ>(brush));
        const HGDIOBJ old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
        Ellipse(dc, x - radius, y - radius, x + radius, y + radius);
        SelectObject(dc, old_pen);
        SelectObject(dc, old);
        DeleteObject(reinterpret_cast<HGDIOBJ>(brush));
    }

    void panel(HDC dc, int x, int y, int width, int height)
    {
        fill(dc, x + 4, y + 5, width, height, RGB(3, 5, 8));
        fill(dc, x, y, width, height, kPanel);
        fill(dc, x + 2, y + 2, width - 4, 4, kPanelRaised);
        outline(dc, x, y, width, height, RGB(67, 82, 99));
        fill(dc, x + 14, y, width - 28, 3, kYellow);
    }

    void draw_backdrop(HDC dc, int arena)
    {
        const ArenaInfo& stage = kArenas[static_cast<std::size_t>(arena)];
        fill(dc, 0, 0, kCanvasWidth, kCanvasHeight, stage.sky);
        for (int band = 0; band < 18; ++band) {
            const int y = band * 530 / 18;
            const COLORREF shade = blend(stage.sky, RGB(4, 6, 9), band * 4);
            fill(dc, 0, y, kCanvasWidth, 30, shade);
        }
        // Layered skyline, beams and arena structures are generated from fixed geometry.
        for (int i = 0; i < 15; ++i) {
            const int x = (i * 107 + 23) % kCanvasWidth;
            const int height = 55 + ((i * 41) % 170);
            fill(dc, x, 465 - height, 48 + (i % 4) * 16, height,
                 blend(stage.sky, RGB(8, 11, 16), 47));
            for (int row = 0; row < height / 24; ++row) {
                for (int column = 0; column < 3; ++column) {
                    if ((i + row + column) % 3 == 0) {
                        fill(dc, x + 8 + column * 14, 480 - height + row * 23,
                             5, 8, blend(stage.glow, stage.sky, 55));
                    }
                }
            }
        }
        fill(dc, 0, 465, kCanvasWidth, 255, stage.floor);
        for (int y = 490; y < kCanvasHeight; y += 38) {
            stroke(dc, 0, y, kCanvasWidth, y, blend(stage.floor, RGB(4, 7, 10), 45));
        }
        for (int x = -500; x < 1800; x += 120) {
            stroke(dc, 640, 465, x, kCanvasHeight, blend(stage.floor, stage.glow, 18));
        }
        stroke(dc, 0, 465, kCanvasWidth, 465, stage.glow, 3);
        fill(dc, 0, 0, kCanvasWidth, 5, kYellow);
    }

    void draw_fighter(HDC dc, int x, int baseline, int fighter_index,
                      const FighterCombatState& state, CombatAction action,
                      bool left_side)
    {
        const FighterInfo& fighter = kFighters[static_cast<std::size_t>(fighter_index)];
        const MotionClip clip = motionClipForCombat(state.motion, action, state.attack_side);
        const std::size_t frames = std::max<std::size_t>(1U, motionFrameCount(clip));
        const std::size_t frame = static_cast<std::size_t>((presentation_tick_ / 4U) % frames);
        const FighterMotionPose pose = sampleFighterMotion(
            static_cast<std::size_t>(fighter_index), clip, frame, state.facing);

        const float scale = 1.82F;
        const int hip_x = x + static_cast<int>(pose.body_lean * 0.35F);
        const int hip_y = baseline - 76 + static_cast<int>(pose.body_bob);
        const auto point = [&](MotionPoint p) {
            return POINT{hip_x + static_cast<int>(p.x * scale),
                         hip_y + static_cast<int>(p.y * scale)};
        };
        const POINT left_elbow = point(pose.left_elbow);
        const POINT left_hand = point(pose.left_hand);
        const POINT right_elbow = point(pose.right_elbow);
        const POINT right_hand = point(pose.right_hand);
        const POINT left_knee = point(pose.left_knee);
        const POINT left_foot = point(pose.left_foot);
        const POINT right_knee = point(pose.right_knee);
        const POINT right_foot = point(pose.right_foot);
        const COLORREF body = left_side ? RGB(239, 238, 227) : RGB(179, 190, 205);
        const COLORREF shadow = RGB(3, 5, 8);
        const COLORREF accent = fighter.accent;

        // Ground shadow and stylized full-body vector silhouette.
        disk(dc, x, baseline + 2, 40, blend(stage_floor(), shadow, 70));
        stroke(dc, hip_x - 16, hip_y - 4, left_knee.x, left_knee.y, shadow, 13);
        stroke(dc, hip_x + 16, hip_y - 4, right_knee.x, right_knee.y, shadow, 13);
        stroke(dc, left_knee.x, left_knee.y, left_foot.x, left_foot.y, shadow, 12);
        stroke(dc, right_knee.x, right_knee.y, right_foot.x, right_foot.y, shadow, 12);
        stroke(dc, hip_x, hip_y - 8, hip_x, hip_y - 81, shadow, 28);
        stroke(dc, hip_x, hip_y - 8, hip_x, hip_y - 81, body, 20);
        stroke(dc, hip_x - 8, hip_y - 63, left_elbow.x, left_elbow.y, shadow, 12);
        stroke(dc, left_elbow.x, left_elbow.y, left_hand.x, left_hand.y, shadow, 10);
        stroke(dc, hip_x + 8, hip_y - 63, right_elbow.x, right_elbow.y, shadow, 12);
        stroke(dc, right_elbow.x, right_elbow.y, right_hand.x, right_hand.y, shadow, 10);
        stroke(dc, hip_x - 16, hip_y - 4, left_knee.x, left_knee.y, accent, 7);
        stroke(dc, hip_x + 16, hip_y - 4, right_knee.x, right_knee.y, accent, 7);
        stroke(dc, left_knee.x, left_knee.y, left_foot.x, left_foot.y, body, 6);
        stroke(dc, right_knee.x, right_knee.y, right_foot.x, right_foot.y, body, 6);
        stroke(dc, hip_x - 8, hip_y - 63, left_elbow.x, left_elbow.y, body, 6);
        stroke(dc, left_elbow.x, left_elbow.y, left_hand.x, left_hand.y, accent, 7);
        stroke(dc, hip_x + 8, hip_y - 63, right_elbow.x, right_elbow.y, body, 6);
        stroke(dc, right_elbow.x, right_elbow.y, right_hand.x, right_hand.y, accent, 7);
        disk(dc, hip_x, hip_y - 104 + static_cast<int>(pose.head_tilt), 17, shadow);
        disk(dc, hip_x, hip_y - 104 + static_cast<int>(pose.head_tilt), 13, body);
        fill(dc, hip_x - 12, hip_y - 83, 24, 5, accent);
        disk(dc, left_hand.x, left_hand.y, 5, body);
        disk(dc, right_hand.x, right_hand.y, 5, body);
        if (state.guarding) {
            outline(dc, x - 52, baseline - 143, 104, 132, accent, 2);
        }
        if (state.motion == CombatMotion::Knockout) {
            text(dc, x - 54, baseline - 170, "K.O.", kYellow, 27, true);
        }
    }

    COLORREF stage_floor() const noexcept
    {
        return kArenas[static_cast<std::size_t>(arena_)].floor;
    }

    void draw_health_bar(HDC dc, int x, int y, int width, int health,
                         int maximum, bool right_aligned)
    {
        fill(dc, x, y, width, 18, RGB(47, 51, 58));
        const int safe_max = std::max(1, maximum);
        const int amount = std::clamp(health, 0, safe_max) * width / safe_max;
        const COLORREF hue = health * 100 / safe_max < 25 ? kRed : kGreen;
        if (right_aligned) fill(dc, x + width - amount, y, amount, 18, hue);
        else fill(dc, x, y, amount, 18, hue);
        outline(dc, x, y, width, 18, RGB(234, 235, 231));
    }

    void draw_action_slots(HDC dc, int x, int y, int player, int active_cell)
    {
        for (int slot = 0; slot < 8; ++slot) {
            const int cell_x = x + slot * 69;
            const bool active = slot == active_cell;
            const bool complete = slot < active_cell;
            const CombatAction action = plans_[static_cast<std::size_t>(player)]
                [static_cast<std::size_t>(slot)];
            COLORREF color = action == CombatAction::Hand ? RGB(129, 73, 57)
                : action == CombatAction::Foot ? RGB(55, 91, 128) : RGB(68, 108, 73);
            if (active) color = kRed;
            else if (!complete) color = blend(color, kPanel, 40);
            fill(dc, cell_x, y, 61, 38, color);
            outline(dc, cell_x, y, 61, 38, active ? kYellow : RGB(110, 120, 130),
                    active ? 3 : 1);
            text(dc, cell_x + 12, y + 8,
                 std::to_string(slot + 1) + "  " + action_code(action),
                 kPaper, 14, true);
        }
    }

    void draw_title()
    {
        HDC dc = back_dc_;
        draw_backdrop(dc, 0);
        panel(dc, 80, 76, 535, 545);
        text(dc, 122, 120, "POTREBY", kPaper, 62, true);
        text(dc, 126, 194, "TACTICAL ARCADE FIGHTING", kYellow, 18, true);
        fill(dc, 124, 231, 420, 3, kYellow);
        text(dc, 124, 279, "01   ARCADE RUN", kPaper, 24, true);
        text(dc, 124, 327, "02   LOCAL VERSUS", kPaper, 24, true);
        text(dc, 124, 375, "03   TRAINING DOJO", kPaper, 24, true);
        text(dc, 126, 451, "29 FIGHTERS  /  9 ARENAS  /  60 HZ", kMuted, 15, true);
        text(dc, 126, 486, "8 SLOTS. HAND / FOOT / GUARD.", kMuted, 15, true);
        text(dc, 126, 521, "BEST OF THREE. FIRST TO TWO.", kMuted, 15, true);
        text(dc, 126, 582, "PRESS 1 / 2 / 3 OR ENTER", kYellow, 16, true);
        // Hero silhouettes are drawn with the same procedural skeletal renderer used in combat.
        FighterCombatState one{}; one.name = "VAYN"; one.x = 0; one.facing = 1;
        FighterCombatState two{}; two.name = "MORVA"; two.x = 0; two.facing = -1;
        draw_fighter(dc, 840, 590, 0, one, CombatAction::Guard, true);
        draw_fighter(dc, 1080, 590, 1, two, CombatAction::Guard, false);
        text(dc, 760, 654, "VAYN  /  YELLOW STANDARD", kYellow, 14, true);
        text(dc, 1000, 680, "MORVA  /  VIOLET SHIFT", RGB(197,171,255), 14, true);
        text(dc, 1010, 42, "WINS " + std::to_string(wins_) +
             "     LOSSES " + std::to_string(losses_), kPaper, 15, true);
        text(dc, 40, 670, "ESC  QUIT", kMuted, 13);
    }

    void draw_select()
    {
        HDC dc = back_dc_;
        draw_backdrop(dc, arena_);
        panel(dc, 54, 45, 1172, 622);
        text(dc, 90, 80, "SELECT YOUR FIGHTERS", kPaper, 27, true);
        text(dc, 92, 118, "LEFT / RIGHT: PLAYER ONE    J / L: PLAYER TWO    [ / ]: ARENA",
             kMuted, 14);
        const FighterInfo& first = kFighters[static_cast<std::size_t>(fighter_one_)];
        const FighterInfo& second = kFighters[static_cast<std::size_t>(fighter_two_)];
        panel(dc, 92, 160, 500, 385);
        panel(dc, 688, 160, 500, 385);
        text(dc, 122, 202, "PLAYER ONE", kYellow, 16, true);
        text(dc, 122, 262, first.name, first.accent, 43, true);
        text(dc, 124, 301, first.alias, kPaper, 15, true);
        draw_fighter(dc, 335, 488, fighter_one_, idle_state(first.name, 1),
                     CombatAction::Guard, true);
        text(dc, 124, 510, "HP " + std::to_string(first.hp) +
             "   HAND " + std::to_string(first.hand) +
             "   FOOT " + std::to_string(first.foot), kMuted, 14);
        text(dc, 718, 202, mode_ == PlayMode::Versus ? "PLAYER TWO" : "CPU OPPONENT",
             RGB(151,184,232), 16, true);
        text(dc, 718, 262, second.name, second.accent, 43, true);
        text(dc, 720, 301, second.alias, kPaper, 15, true);
        draw_fighter(dc, 930, 488, fighter_two_, idle_state(second.name, -1),
                     CombatAction::Guard, false);
        text(dc, 720, 510, "HP " + std::to_string(second.hp) +
             "   HAND " + std::to_string(second.hand) +
             "   FOOT " + std::to_string(second.foot), kMuted, 14);
        text(dc, 92, 586, "ARENA", kYellow, 14, true);
        text(dc, 170, 582, kArenas[static_cast<std::size_t>(arena_)].name,
             kPaper, 20, true);
        text(dc, 92, 622, mode_ == PlayMode::Versus
             ? "ENTER: LOCK BOTH FIGHTERS AND BUILD THE FIRST PLAN"
             : "ENTER: CONFIRM FIGHTERS AND BUILD THE FIRST PLAN", kYellow, 15, true);
        text(dc, 92, 649, "ESC: MAIN MENU", kMuted, 13);
    }

    FighterCombatState idle_state(const char* name, int facing) const
    {
        FighterCombatState state{};
        state.name = name;
        state.health = 1000;
        state.facing = facing;
        state.motion = CombatMotion::Idle;
        return state;
    }

    void draw_plan()
    {
        HDC dc = back_dc_;
        draw_backdrop(dc, arena_);
        panel(dc, 45, 35, 1190, 650);
        text(dc, 78, 72, "ROUND " + std::to_string(series_.current_round()) +
             " / 3   -   TACTICAL PLAN", kPaper, 28, true);
        text(dc, 80, 111, "FILL ALL EIGHT CELLS. EACH CELL ACCEPTS ONE ACTION.",
             kMuted, 15, true);

        draw_plan_player(dc, 80, 155, 0, fighter_one_, kYellow);
        if (mode_ == PlayMode::Versus) {
            draw_plan_player(dc, 80, 350, 1, fighter_two_, RGB(151,184,232));
        } else {
            panel(dc, 80, 350, 1110, 142);
            text(dc, 112, 390, "CPU TACTICS", RGB(151,184,232), 18, true);
            text(dc, 112, 426, "Opponent plan is generated from a seeded adaptive strategy.",
                 kPaper, 15);
            text(dc, 112, 458, "No hidden manual inputs are accepted after the plan is locked.",
                 kMuted, 14);
        }

        panel(dc, 80, 525, 1110, 120);
        text(dc, 112, 559, "P1  Z = HAND     X = FOOT     C = GUARD     BACKSPACE = UNDO",
             kYellow, 15, true);
        text(dc, 112, 592, "P2  N = HAND     M = FOOT     , = GUARD     DELETE = UNDO",
             RGB(151,184,232), 15, true);
        text(dc, 112, 622, "Both plans complete at 8/8  ->  automatic 60 Hz round simulation",
             kMuted, 14);
    }

    void draw_plan_player(HDC dc, int x, int y, int player, int fighter, COLORREF accent)
    {
        panel(dc, x, y, 1110, 166);
        const bool complete = plan_size_[static_cast<std::size_t>(player)] == 8;
        text(dc, x + 30, y + 36,
             std::string(player == 0 ? "PLAYER ONE  /  " : "PLAYER TWO  /  ") +
                 kFighters[static_cast<std::size_t>(fighter)].name,
             accent, 18, true);
        text(dc, x + 835, y + 36,
             std::to_string(plan_size_[static_cast<std::size_t>(player)]) + " / 8",
             complete ? kGreen : kYellow, 17, true);
        for (int slot = 0; slot < 8; ++slot) {
            const int sx = x + 30 + slot * 130;
            const bool filled = slot < plan_size_[static_cast<std::size_t>(player)];
            fill(dc, sx, y + 58, 112, 62,
                 filled ? blend(accent, kPanel, 68) : RGB(36,43,52));
            outline(dc, sx, y + 58, 112, 62, filled ? accent : RGB(72,82,94), 2);
            const std::string code = filled
                ? action_code(plans_[static_cast<std::size_t>(player)]
                    [static_cast<std::size_t>(slot)]) : "-";
            text(dc, sx + 42, y + 74, code, filled ? kPaper : kMuted, 24, true);
            text(dc, sx + 48, y + 125, std::to_string(slot + 1), kMuted, 11);
        }
    }

    void draw_fight()
    {
        HDC dc = back_dc_;
        draw_backdrop(dc, arena_);
        const auto& first = combat_.player_one();
        const auto& second = combat_.player_two();
        const int current_cell = std::clamp(combat_.current_cell(), 0, 7);
        draw_fighter(dc, first.x, 530 - first.jump_height, fighter_one_, first,
                     plans_[0][static_cast<std::size_t>(current_cell)], true);
        draw_fighter(dc, second.x, 530 - second.jump_height, fighter_two_, second,
                     plans_[1][static_cast<std::size_t>(current_cell)], false);

        panel(dc, 30, 22, 500, 73);
        panel(dc, 750, 22, 500, 73);
        text(dc, 55, 52, kFighters[static_cast<std::size_t>(fighter_one_)].name,
             kYellow, 19, true);
        text(dc, 775, 52, kFighters[static_cast<std::size_t>(fighter_two_)].name,
             kFighters[static_cast<std::size_t>(fighter_two_)].accent, 19, true);
        draw_health_bar(dc, 55, 65, 430, first.health,
            kFighters[static_cast<std::size_t>(fighter_one_)].hp, false);
        draw_health_bar(dc, 775, 65, 430, second.health,
            kFighters[static_cast<std::size_t>(fighter_two_)].hp, true);

        panel(dc, 540, 20, 200, 92);
        centered(dc, 48, "ROUND " + std::to_string(series_.current_round()) + " / 3",
                 kPaper, 17, true);
        centered(dc, 80, "SCORE  " + std::to_string(series_.wins(0)) +
                 " : " + std::to_string(series_.wins(1)), kYellow, 17, true);
        text(dc, 500, 144, "CELL " + std::to_string(current_cell + 1) + " / 8",
             kYellow, 20, true);
        text(dc, 745, 144, "PHASE " +
             std::to_string(std::max(1, combat_.current_procedure() + 1)) + " / 15",
             kPaper, 15, true);
        const int duration = std::max(1, combat_.current_cell_duration_ticks());
        const int elapsed = combat_.current_cell_elapsed_ticks();
        fill(dc, 430, 166, 420, 12, RGB(42,46,52));
        fill(dc, 430, 166, 420 * std::min(duration, elapsed) / duration, 12, kYellow);

        draw_action_slots(dc, 52, 615, 0, current_cell);
        draw_action_slots(dc, 732, 615, 1, current_cell);
        text(dc, 60, 592, last_event_, kPaper, 14, true);
        if (impact_flash_ > 0) {
            outline(dc, 0, 0, kCanvasWidth - 2, kCanvasHeight - 2, kYellow, impact_flash_ > 4 ? 5 : 2);
        }
        if (paused_) {
            fill(dc, 410, 270, 460, 150, RGB(10,13,18));
            outline(dc, 410, 270, 460, 150, kYellow, 3);
            centered(dc, 320, "PAUSED", kYellow, 34, true);
            centered(dc, 367, "SPACE OR ENTER TO RESUME", kPaper, 15, true);
        }
    }

    void draw_result()
    {
        HDC dc = back_dc_;
        draw_backdrop(dc, arena_);
        panel(dc, 230, 95, 820, 520);
        const MatchOutcome outcome = series_.outcome();
        const bool draw = outcome == MatchOutcome::Draw;
        const int winner = outcome == MatchOutcome::PlayerOne ? 0 : 1;
        centered(dc, 148, draw ? "MATCH DRAW" :
            (winner == 0 ? "PLAYER ONE WINS" : "PLAYER TWO WINS"),
            draw ? kYellow : (winner == 0 ? kYellow : kFighters[static_cast<std::size_t>(fighter_two_)].accent),
            34, true);
        centered(dc, 220, draw ? "EVENLY MATCHED" :
            kFighters[static_cast<std::size_t>(winner == 0 ? fighter_one_ : fighter_two_)].name,
            kPaper, 24, true);
        centered(dc, 292, "SERIES SCORE   " + std::to_string(series_.wins(0)) +
            "  :  " + std::to_string(series_.wins(1)), kYellow, 26, true);
        centered(dc, 353, "ROUNDS PLAYED   " + std::to_string(series_.rounds_played()) +
            " / 3", kPaper, 18, true);
        centered(dc, 403, "TOTAL HEALTH   " +
            std::to_string(series_.remaining_health_total(0)) + "  :  " +
            std::to_string(series_.remaining_health_total(1)), kMuted, 17, true);
        centered(dc, 492, "ENTER  REMATCH       ESC  MAIN MENU", kYellow, 17, true);
        centered(dc, 552, "WINS " + std::to_string(wins_) +
            "        LOSSES " + std::to_string(losses_), kMuted, 15);
    }

    void render()
    {
        if (!back_dc_) return;
        switch (scene_) {
        case Scene::Title: draw_title(); break;
        case Scene::Select: draw_select(); break;
        case Scene::Plan: draw_plan(); break;
        case Scene::Fight: draw_fight(); break;
        case Scene::Result: draw_result(); break;
        }
        // A small status footer survives every state transition.
        text(back_dc_, 28, 698, "POTREBY  /  NATIVE WINDOWS BUILD  /  DETERMINISTIC 60 HZ",
             kMuted, 10, true);
    }

    void paint()
    {
        PAINTSTRUCT paint_state{};
        HDC dc = BeginPaint(window_, &paint_state);
        RECT client{};
        GetClientRect(window_, &client);
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        if (back_dc_) {
            const int client_width = client.right - client.left;
            const int client_height = client.bottom - client.top;
            const double scale = std::min(
                static_cast<double>(client_width) / kCanvasWidth,
                static_cast<double>(client_height) / kCanvasHeight);
            const int width = static_cast<int>(kCanvasWidth * scale);
            const int height = static_cast<int>(kCanvasHeight * scale);
            const int x = (client_width - width) / 2;
            const int y = (client_height - height) / 2;
            SetStretchBltMode(dc, HALFTONE);
            StretchBlt(dc, x, y, width, height, back_dc_, 0, 0,
                       kCanvasWidth, kCanvasHeight, SRCCOPY);
        }
        EndPaint(window_, &paint_state);
    }

    void update()
    {
        ++presentation_tick_;
        if (impact_flash_ > 0) --impact_flash_;
        if (scene_ != Scene::Fight) {
            previous_frame_ = Clock::now();
            return;
        }
        // A finished round is inactive by contract. Resolve it before testing
        // active(), otherwise the match would remain on the final fight frame.
        if (combat_.finished()) {
            complete_round();
            previous_frame_ = Clock::now();
            return;
        }
        if (paused_ || !combat_.active()) {
            previous_frame_ = Clock::now();
            return;
        }
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - previous_frame_).count();
        previous_frame_ = now;
        combat_.advance(elapsed);
        const auto& events = combat_.events();
        if (!events.empty()) {
            const CombatEvent& event = events.back();
            if (event.sequence != last_event_sequence_) {
                last_event_sequence_ = event.sequence;
                last_event_ = event.message;
                if (event.type == CombatEventType::HitConnected ||
                    event.type == CombatEventType::CounterConnected) {
                    impact_flash_ = 9;
                }
            }
        }
        if (combat_.finished()) complete_round();
    }

    void start_match()
    {
        series_.reset();
        start_round_plan();
    }

    void start_round_plan()
    {
        plans_[0].fill(CombatAction::Guard);
        plans_[1].fill(CombatAction::Guard);
        plan_size_ = {0, 0};
        scene_ = Scene::Plan;
        last_event_ = "PLAN LOCKED ONLY WHEN BOTH SIDES HAVE 8 / 8 ACTIONS.";
        previous_frame_ = Clock::now();
    }

    void create_cpu_plan()
    {
        std::array<int, 3> frequency{};
        for (const CombatAction action : plans_[0]) {
            ++frequency[static_cast<std::size_t>(action)];
        }
        const auto dominant = static_cast<std::size_t>(
            std::max_element(frequency.begin(), frequency.end()) - frequency.begin());
        // Counter the player's most-used choice, but mix in seeded variation so
        // the opponent does not become a deterministic one-button script.
        constexpr std::array<CombatAction, 3> counters{
            CombatAction::Guard, CombatAction::Hand, CombatAction::Foot
        };
        const CombatAction counter = counters[dominant];
        for (std::size_t i = 0; i < kCombatCellCount; ++i) {
            const std::uint32_t roll = random_() % 100U;
            CombatAction action = roll < 58U ? counter
                : roll < 78U ? CombatAction::Hand
                : roll < 92U ? CombatAction::Foot : CombatAction::Guard;
            if (i > 0 && action == plans_[1][i - 1] && roll < 76U) {
                action = action == CombatAction::Hand ? CombatAction::Guard
                    : action == CombatAction::Foot ? CombatAction::Hand
                    : CombatAction::Foot;
            }
            plans_[1][i] = action;
        }
        plan_size_[1] = 8;
    }

    void append_action(int player, CombatAction action)
    {
        if (scene_ != Scene::Plan || player < 0 || player > 1 ||
            plan_size_[static_cast<std::size_t>(player)] >= 8 ||
            (player == 1 && mode_ != PlayMode::Versus)) return;
        const std::size_t index = static_cast<std::size_t>(plan_size_[static_cast<std::size_t>(player)]);
        plans_[static_cast<std::size_t>(player)][index] = action;
        ++plan_size_[static_cast<std::size_t>(player)];
        if (player == 0 && mode_ != PlayMode::Versus && plan_size_[0] == 8) {
            create_cpu_plan();
        }
        if (plan_size_[0] == 8 && plan_size_[1] == 8) start_combat_round();
    }

    void undo_action(int player)
    {
        if (scene_ != Scene::Plan || player < 0 || player > 1 ||
            (player == 1 && mode_ != PlayMode::Versus)) return;
        int& count = plan_size_[static_cast<std::size_t>(player)];
        if (count <= 0) return;
        --count;
        plans_[static_cast<std::size_t>(player)][static_cast<std::size_t>(count)] =
            CombatAction::Guard;
    }

    void start_combat_round()
    {
        ProceduralCombatConfig config{};
        const FighterInfo& one = kFighters[static_cast<std::size_t>(fighter_one_)];
        const FighterInfo& two = kFighters[static_cast<std::size_t>(fighter_two_)];
        config.player_one = {one.name, one.hp, one.hand, one.foot, one.speed, one.guard};
        config.player_two = {two.name, two.hp, two.hand, two.foot, two.speed, two.guard};
        config.arena_width = kCanvasWidth;
        config.player_one_start_x = 360;
        config.player_two_start_x = 920;
        config.min_cell_seconds = 5;
        config.max_cell_seconds = 15;
        config.seed = seed_++ ^ static_cast<std::uint32_t>((fighter_one_ + 1) * 0x9e3779b9U)
            ^ static_cast<std::uint32_t>((fighter_two_ + 1) * 0x85ebca6bU)
            ^ static_cast<std::uint32_t>(series_.current_round() * 0xc2b2ae35U);
        combat_.start(config, plans_[0], plans_[1]);
        last_event_sequence_ = 0;
        last_event_ = "ROUND LIVE - NO MANUAL ATTACK INPUTS.";
        paused_ = false;
        scene_ = Scene::Fight;
        previous_frame_ = Clock::now();
    }

    void complete_round()
    {
        const int winner = combat_.winner();
        const MatchOutcome result = series_.complete_round(
            winner, combat_.player_one().health, combat_.player_two().health);
        if (result == MatchOutcome::Ongoing) {
            start_round_plan();
            last_event_ = "NEXT ROUND - BUILD A NEW EIGHT-CELL PLAN.";
            return;
        }
        if (result == MatchOutcome::PlayerOne) ++wins_;
        else if (result == MatchOutcome::PlayerTwo) ++losses_;
        save_profile();
        scene_ = Scene::Result;
    }

    void start_new_match()
    {
        scene_ = Scene::Select;
        fighter_one_ = std::clamp(fighter_one_, 0, static_cast<int>(kFighters.size()) - 1);
        fighter_two_ = std::clamp(fighter_two_, 0, static_cast<int>(kFighters.size()) - 1);
    }

    void choose_mode(PlayMode mode)
    {
        mode_ = mode;
        start_new_match();
    }

    void handle_key(WPARAM key)
    {
        if (key == VK_ESCAPE) {
            switch (scene_) {
            case Scene::Title:
                DestroyWindow(window_);
                break;
            case Scene::Select:
                scene_ = Scene::Title;
                break;
            case Scene::Plan:
                scene_ = Scene::Select;
                break;
            case Scene::Fight:
                paused_ = !paused_;
                break;
            case Scene::Result:
                scene_ = Scene::Title;
                break;
            }
            return;
        }

        switch (scene_) {
        case Scene::Title:
            if (key == '1' || key == VK_RETURN) choose_mode(PlayMode::Arcade);
            else if (key == '2') choose_mode(PlayMode::Versus);
            else if (key == '3') choose_mode(PlayMode::Training);
            break;

        case Scene::Select:
            if (key == VK_LEFT) fighter_one_ = (fighter_one_ + 28) % 29;
            else if (key == VK_RIGHT) fighter_one_ = (fighter_one_ + 1) % 29;
            else if (mode_ == PlayMode::Versus && key == 'J')
                fighter_two_ = (fighter_two_ + 28) % 29;
            else if (mode_ == PlayMode::Versus && key == 'L')
                fighter_two_ = (fighter_two_ + 1) % 29;
            else if (key == VK_OEM_4) arena_ = (arena_ + 8) % 9;
            else if (key == VK_OEM_6) arena_ = (arena_ + 1) % 9;
            else if (key == VK_RETURN) start_match();
            break;

        case Scene::Plan:
            if (key == 'Z') append_action(0, CombatAction::Hand);
            else if (key == 'X') append_action(0, CombatAction::Foot);
            else if (key == 'C') append_action(0, CombatAction::Guard);
            else if (mode_ == PlayMode::Versus && key == 'N') append_action(1, CombatAction::Hand);
            else if (mode_ == PlayMode::Versus && key == 'M') append_action(1, CombatAction::Foot);
            else if (mode_ == PlayMode::Versus && key == VK_OEM_COMMA)
                append_action(1, CombatAction::Guard);
            else if (key == VK_BACK) undo_action(0);
            else if (key == VK_DELETE) undo_action(1);
            break;

        case Scene::Fight:
            if (key == VK_SPACE || key == VK_RETURN) paused_ = !paused_;
            break;

        case Scene::Result:
            if (key == VK_RETURN) start_new_match();
            break;
        }
    }

    void load_profile()
    {
        std::array<wchar_t, 32768> app_data{};
        const DWORD length = GetEnvironmentVariableW(
            L"LOCALAPPDATA", app_data.data(), static_cast<DWORD>(app_data.size()));
        const std::filesystem::path root = length > 0 &&
            static_cast<std::size_t>(length) < app_data.size()
            ? std::filesystem::path(std::wstring(app_data.data(), length))
            : std::filesystem::current_path();
        profile_path_ = root / L"Potreby" / L"profile.dat";
        std::ifstream input(profile_path_);
        if (input) {
            int loaded_wins = 0;
            int loaded_losses = 0;
            if (input >> loaded_wins >> loaded_losses &&
                loaded_wins >= 0 && loaded_losses >= 0) {
                wins_ = loaded_wins;
                losses_ = loaded_losses;
            }
        }
    }

    void save_profile()
    {
        std::error_code error;
        std::filesystem::create_directories(profile_path_.parent_path(), error);
        if (error) return;
        auto temporary = profile_path_;
        temporary += L".tmp";
        {
            std::ofstream output(temporary, std::ios::trunc);
            if (!output) return;
            output << wins_ << ' ' << losses_ << '\n';
            if (!output) return;
        }
        std::filesystem::rename(temporary, profile_path_, error);
        if (error) {
            std::filesystem::remove(profile_path_, error);
            error.clear();
            std::filesystem::rename(temporary, profile_path_, error);
        }
    }

    std::uint64_t last_event_sequence_ = 0;
};

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDPIAware();
    WindowsGame game;
    return game.run(instance);
}
