#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "procedural_combat.hpp"
#include "fighter_motion.hpp"
#include "match_series.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace {
using namespace potreby;
using Clock = std::chrono::steady_clock;

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr int kFloorY = 536;
constexpr UINT_PTR kTimerId = 1;
constexpr UINT kTimerIntervalMs = 16;

constexpr COLORREF kBlack = RGB(8, 10, 14);
constexpr COLORREF kPanel = RGB(18, 21, 28);
constexpr COLORREF kPanelRaised = RGB(29, 33, 41);
constexpr COLORREF kWhite = RGB(239, 241, 244);
constexpr COLORREF kMuted = RGB(151, 159, 171);
constexpr COLORREF kYellow = RGB(255, 230, 0);
constexpr COLORREF kCyan = RGB(94, 218, 230);
constexpr COLORREF kOrange = RGB(255, 160, 72);
constexpr COLORREF kRed = RGB(239, 83, 89);
constexpr COLORREF kGreen = RGB(115, 216, 146);

struct FighterInfo {
    const char* id;
    const wchar_t* name;
    const wchar_t* title;
    int health;
    int hand;
    int foot;
    int speed;
    int guard;
    COLORREF ink;
    COLORREF accent;
};

constexpr std::array<FighterInfo, kPotrebyFighterCount> kFighters{{
    {"vayn", L"VAYN", L"THE YELLOW STANDARD", 1000, 68, 82, 7, 100, RGB(22,24,29), RGB(255,230,0)},
    {"morva", L"MORVA", L"THE VIOLET SHIFT", 960, 62, 85, 8, 98, RGB(34,28,52), RGB(177,145,255)},
    {"kairo", L"KAIRO", L"THE GLASS CANNON", 940, 74, 67, 7, 92, RGB(30,44,62), RGB(94,165,230)},
    {"vyra", L"VYRA", L"THE BLUE GUARD", 980, 66, 78, 8, 95, RGB(26,44,63), RGB(80,170,255)},
    {"rune", L"RUNE", L"THE IRON PROTOCOL", 1080, 78, 70, 4, 110, RGB(45,50,56), RGB(255,220,44)},
    {"brix", L"BRIX", L"THE GOLDEN GRIN", 1030, 75, 72, 5, 102, RGB(49,31,26), RGB(255,181,64)},
    {"shade", L"SHADE", L"THE BLACK VEIL", 930, 70, 83, 8, 86, RGB(20,18,34), RGB(177,145,255)},
    {"kreo", L"KREO", L"THE NIGHT SKETCH", 1010, 80, 62, 5, 108, RGB(25,29,38), RGB(210,220,248)},
    {"vexa", L"VEXA", L"THE CLEAN ANSWER", 970, 73, 79, 7, 105, RGB(38,31,31), RGB(255,211,75)},
    {"lyra", L"LYRA", L"THE SIDEWIND", 945, 60, 82, 9, 88, RGB(56,45,35), RGB(221,194,136)},
    {"marz", L"MARZ", L"THE RED CIRCUIT", 950, 78, 68, 7, 92, RGB(38,32,43), RGB(245,129,79)},
    {"nyx", L"NYX", L"THE SILENT EDGE", 980, 71, 84, 8, 94, RGB(28,27,33), RGB(187,180,205)},
    {"boro", L"BORO", L"THE LAST SIP", 1080, 82, 66, 4, 108, RGB(55,58,62), RGB(255,230,0)},
    {"mako", L"MAKO", L"THE PINK MIRAGE", 930, 76, 78, 9, 88, RGB(37,26,45), RGB(244,80,188)},
    {"grip", L"GRIP", L"THE IRON GRAPPLER", 1060, 82, 78, 6, 101, RGB(29,44,64), RGB(232,73,55)},
    {"duka", L"DUKA", L"THE QUICK WING", 950, 64, 84, 9, 91, RGB(42,35,25), RGB(255,202,48)},
    {"klo", L"KLO", L"THE TACTICAL MIND", 970, 76, 70, 6, 104, RGB(50,43,34), RGB(191,151,95)},
    {"ilix", L"ILIX", L"THE BLUE VECTOR", 955, 70, 87, 9, 90, RGB(28,55,82), RGB(91,169,235)},
    {"helix", L"HELIX", L"THE STEEL WALL", 1130, 86, 72, 3, 118, RGB(64,70,77), RGB(230,190,74)},
    {"brut", L"BRUT", L"THE BIG IMPACT", 1100, 88, 68, 4, 106, RGB(48,32,26), RGB(244,164,55)},
    {"vanta", L"VANTA", L"THE VIOLET HUNT", 930, 73, 86, 9, 89, RGB(42,29,55), RGB(179,111,231)},
    {"null", L"NULL", L"THE QUIET END", 1010, 66, 77, 5, 120, RGB(24,25,31), RGB(177,184,194)},
    {"saint", L"SAINT", L"THE GOLDEN FORM", 975, 76, 80, 8, 97, RGB(45,37,29), RGB(200,184,112)},
    {"fray", L"FRAY", L"THE BREAKING POINT", 940, 67, 84, 9, 90, RGB(54,39,42), RGB(224,123,154)},
    {"lux", L"LUX", L"THE CIRCUIT SPARK", 960, 79, 74, 8, 94, RGB(31,47,51), RGB(88,193,191)},
    {"klyra", L"KLYRA", L"THE PURPLE THREAD", 955, 72, 86, 7, 98, RGB(49,34,64), RGB(172,132,218)},
    {"torq", L"TORQ", L"THE WORKSHOP BRUTE", 1090, 84, 71, 4, 110, RGB(46,47,42), RGB(225,190,74)},
    {"riot", L"RIOT", L"THE PINK RIOT", 935, 81, 76, 9, 88, RGB(61,34,53), RGB(232,91,166)},
    {"oxide", L"OXIDE", L"THE TOXIC VEIL", 985, 74, 82, 6, 104, RGB(31,49,37), RGB(119,177,92)}
}};

struct ArenaTheme {
    const wchar_t* name;
    COLORREF sky;
    COLORREF skyline;
    COLORREF floor;
    COLORREF glow;
};

constexpr std::array<ArenaTheme, 9> kArenas{{
    {L"FACTORY YARD", RGB(13,19,28), RGB(28,37,48), RGB(30,35,41), kYellow},
    {L"NIGHT BRIDGE", RGB(17,21,43), RGB(33,38,68), RGB(27,31,45), RGB(177,145,255)},
    {L"ARCADE HALL", RGB(13,29,35), RGB(21,48,55), RGB(25,39,44), kCyan},
    {L"HARBOR CRANE", RGB(35,34,40), RGB(58,52,52), RGB(49,45,43), RGB(255,185,92)},
    {L"UNDERGROUND RING", RGB(25,23,29), RGB(42,38,46), RGB(35,31,37), kWhite},
    {L"TOWER ROOFTOP", RGB(22,29,49), RGB(39,48,70), RGB(36,40,52), kYellow},
    {L"NEON DOCK", RGB(12,24,38), RGB(27,43,60), RGB(23,35,48), RGB(90,170,255)},
    {L"16-BIT ROOFTOP", RGB(29,22,47), RGB(50,38,72), RGB(41,33,58), RGB(177,145,255)},
    {L"METRO DEPOT", RGB(20,28,35), RGB(39,47,55), RGB(34,39,43), kYellow}
}};

struct Point {
    int x = 0;
    int y = 0;
};

class Canvas {
public:
    explicit Canvas(HDC dc) : dc_(dc) {}
    ~Canvas() { clear(); }

    void clear() noexcept
    {
        for (auto& item : brushes_) DeleteObject(item.second);
        for (auto& item : pens_) DeleteObject(item.second);
        for (auto& item : fonts_) DeleteObject(item.second);
        brushes_.clear();
        pens_.clear();
        fonts_.clear();
    }

    void fill(int x, int y, int width, int height, COLORREF color)
    {
        if (width <= 0 || height <= 0) return;
        RECT r{x, y, x + width, y + height};
        FillRect(dc_, &r, brush(color));
    }

    void frame(int x, int y, int width, int height, COLORREF color, int penWidth = 1)
    {
        if (width <= 0 || height <= 0) return;
        HGDIOBJ oldPen = SelectObject(dc_, pen(color, penWidth));
        HGDIOBJ oldBrush = SelectObject(dc_, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc_, x, y, x + width, y + height);
        SelectObject(dc_, oldBrush);
        SelectObject(dc_, oldPen);
    }

    void rounded(int x, int y, int width, int height, int radius,
                 COLORREF fillColor, COLORREF edgeColor, int edgeWidth = 1)
    {
        HGDIOBJ oldPen = SelectObject(dc_, pen(edgeColor, edgeWidth));
        HGDIOBJ oldBrush = SelectObject(dc_, brush(fillColor));
        RoundRect(dc_, x, y, x + width, y + height, radius, radius);
        SelectObject(dc_, oldBrush);
        SelectObject(dc_, oldPen);
    }

    void line(int x1, int y1, int x2, int y2, COLORREF color, int width = 2)
    {
        HGDIOBJ oldPen = SelectObject(dc_, pen(color, width));
        MoveToEx(dc_, x1, y1, nullptr);
        LineTo(dc_, x2, y2);
        SelectObject(dc_, oldPen);
    }

    void ellipse(int x, int y, int width, int height,
                 COLORREF fillColor, COLORREF edgeColor, int edgeWidth = 1)
    {
        HGDIOBJ oldPen = SelectObject(dc_, pen(edgeColor, edgeWidth));
        HGDIOBJ oldBrush = SelectObject(dc_, brush(fillColor));
        Ellipse(dc_, x, y, x + width, y + height);
        SelectObject(dc_, oldBrush);
        SelectObject(dc_, oldPen);
    }

    void text(int x, int y, int width, int height, const std::wstring& value,
              COLORREF color = kWhite, int size = 16, bool bold = false,
              UINT alignment = DT_LEFT)
    {
        if (value.empty()) return;
        HGDIOBJ oldFont = SelectObject(dc_, font(size, bold));
        const int oldMode = SetBkMode(dc_, TRANSPARENT);
        const COLORREF oldColor = SetTextColor(dc_, color);
        RECT r{x, y, x + width, y + height};
        DrawTextW(dc_, value.c_str(), static_cast<int>(value.size()), &r,
                  DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | alignment);
        SetTextColor(dc_, oldColor);
        SetBkMode(dc_, oldMode);
        SelectObject(dc_, oldFont);
    }

private:
    HDC dc_{};
    std::unordered_map<std::uint32_t, HBRUSH> brushes_;
    std::unordered_map<std::uint64_t, HPEN> pens_;
    std::unordered_map<std::uint32_t, HFONT> fonts_;

    HBRUSH brush(COLORREF color)
    {
        const auto key = static_cast<std::uint32_t>(color);
        const auto found = brushes_.find(key);
        if (found != brushes_.end()) return found->second;
        HBRUSH value = CreateSolidBrush(color);
        brushes_.emplace(key, value);
        return value;
    }

    HPEN pen(COLORREF color, int width)
    {
        const auto safeWidth = static_cast<std::uint32_t>(std::clamp(width, 1, 12));
        const std::uint64_t key = (static_cast<std::uint64_t>(safeWidth) << 32U) |
                                  static_cast<std::uint32_t>(color);
        const auto found = pens_.find(key);
        if (found != pens_.end()) return found->second;
        HPEN value = CreatePen(PS_SOLID, static_cast<int>(safeWidth), color);
        pens_.emplace(key, value);
        return value;
    }

    HFONT font(int size, bool bold)
    {
        const auto safeSize = static_cast<std::uint32_t>(std::clamp(size, 8, 72));
        const std::uint32_t key = (safeSize << 1U) | (bold ? 1U : 0U);
        const auto found = fonts_.find(key);
        if (found != fonts_.end()) return found->second;
        HFONT value = CreateFontW(-static_cast<int>(safeSize), 0, 0, 0,
            bold ? FW_BOLD : FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Bahnschrift");
        if (!value) {
            value = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        }
        fonts_.emplace(key, value);
        return value;
    }
};

struct BackBuffer {
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ previous{};
    std::unique_ptr<Canvas> canvas;

    bool create(HWND window)
    {
        HDC target = GetDC(window);
        if (!target) return false;
        dc = CreateCompatibleDC(target);
        bitmap = CreateCompatibleBitmap(target, kWidth, kHeight);
        ReleaseDC(window, target);
        if (!dc || !bitmap) return false;
        previous = SelectObject(dc, bitmap);
        canvas = std::make_unique<Canvas>(dc);
        return true;
    }

    ~BackBuffer()
    {
        canvas.reset();
        if (dc && previous) SelectObject(dc, previous);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
    }

    void present(HDC target, const RECT& client) const
    {
        if (!dc) return;
        const int clientWidth = client.right - client.left;
        const int clientHeight = client.bottom - client.top;
        if (clientWidth <= 0 || clientHeight <= 0) return;
        const double scale = std::min(
            static_cast<double>(clientWidth) / kWidth,
            static_cast<double>(clientHeight) / kHeight);
        const int drawWidth = static_cast<int>(std::lround(kWidth * scale));
        const int drawHeight = static_cast<int>(std::lround(kHeight * scale));
        const int left = client.left + (clientWidth - drawWidth) / 2;
        const int top = client.top + (clientHeight - drawHeight) / 2;
        SetStretchBltMode(target, COLORONCOLOR);
        StretchBlt(target, left, top, drawWidth, drawHeight,
                   dc, 0, 0, kWidth, kHeight, SRCCOPY);
    }
};

std::wstring number(int value)
{
    return std::to_wstring(value);
}

std::wstring widen(std::string_view value)
{
    std::wstring result;
    result.reserve(value.size());
    for (unsigned char ch : value) result.push_back(static_cast<wchar_t>(ch));
    return result;
}

CombatAction actionForKey(WPARAM key, bool secondPlayer)
{
    if (!secondPlayer) {
        if (key == 'A') return CombatAction::Hand;
        if (key == 'S') return CombatAction::Foot;
        return CombatAction::Guard;
    }
    if (key == 'J') return CombatAction::Hand;
    if (key == 'K') return CombatAction::Foot;
    return CombatAction::Guard;
}

COLORREF actionColor(CombatAction action)
{
    switch (action) {
    case CombatAction::Hand: return kYellow;
    case CombatAction::Foot: return kOrange;
    case CombatAction::Guard: return kCyan;
    }
    return kWhite;
}

const wchar_t* actionLabel(CombatAction action)
{
    switch (action) {
    case CombatAction::Hand: return L"HAND";
    case CombatAction::Foot: return L"FOOT";
    case CombatAction::Guard: return L"GUARD";
    }
    return L"—";
}

std::uint32_t nextRandom(std::uint32_t& state) noexcept
{
    state ^= state << 13U;
    state ^= state >> 17U;
    state ^= state << 5U;
    return state;
}

ProceduralCombat::Plan buildCpuPlan(const ProceduralCombat::Plan& humanPlan,
                                   int fighterIndex, int roundNumber)
{
    ProceduralCombat::Plan plan{};
    std::uint32_t seed = 0xC0DEF00DU ^
        (static_cast<std::uint32_t>(fighterIndex + 1) * 0x9E3779B9U) ^
        (static_cast<std::uint32_t>(roundNumber) * 0x85EBCA6BU);
    if (seed == 0U) seed = 0xA341316CU;

    for (std::size_t slot = 0; slot < plan.size(); ++slot) {
        const auto roll = nextRandom(seed) % 100U;
        const CombatAction observed = humanPlan[slot];
        const bool predictable = slot > 0U && humanPlan[slot - 1U] == observed;

        if (observed == CombatAction::Guard) {
            plan[slot] = roll < 58U ? CombatAction::Hand : CombatAction::Foot;
        } else if (predictable && roll < 55U) {
            plan[slot] = CombatAction::Guard;
        } else if (observed == CombatAction::Hand) {
            plan[slot] = roll < 38U ? CombatAction::Guard :
                         (roll < 76U ? CombatAction::Foot : CombatAction::Hand);
        } else {
            plan[slot] = roll < 43U ? CombatAction::Guard :
                         (roll < 72U ? CombatAction::Hand : CombatAction::Foot);
        }
    }
    return plan;
}

void drawStage(Canvas& c, int arenaIndex, std::uint64_t tick)
{
    const ArenaTheme& arena = kArenas[static_cast<std::size_t>(
        std::clamp(arenaIndex, 0, static_cast<int>(kArenas.size()) - 1))];
    c.fill(0, 0, kWidth, kHeight, arena.sky);

    for (int band = 0; band < 7; ++band) {
        const int y = 58 + band * 51;
        const int height = 22 + (band % 2) * 9;
        const int shade = 5 + band * 2;
        const COLORREF tint = RGB(
            static_cast<BYTE>(std::min(255, GetRValue(arena.sky) + shade)),
            static_cast<BYTE>(std::min(255, GetGValue(arena.sky) + shade)),
            static_cast<BYTE>(std::min(255, GetBValue(arena.sky) + shade)));
        c.fill(0, y, kWidth, height, tint);
    }

    c.fill(0, 350, kWidth, 185, arena.skyline);
    for (int i = 0; i < 12; ++i) {
        const int buildingWidth = 48 + (i * 17 + arenaIndex * 11) % 58;
        const int buildingHeight = 90 + (i * 37 + arenaIndex * 23) % 145;
        const int x = i * 112 - 15;
        const int y = 535 - buildingHeight;
        c.fill(x, y, buildingWidth, buildingHeight, kPanel);
        c.fill(x + 5, y + 8, buildingWidth - 10, 3, arena.glow);
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 3; ++col) {
                const int wx = x + 9 + col * 13;
                const int wy = y + 22 + row * 23;
                const COLORREF light = ((i + row + col + arenaIndex) % 4 == 0)
                    ? arena.glow : RGB(53, 61, 73);
                c.fill(wx, wy, 5, 9, light);
            }
        }
    }

    c.fill(0, 500, kWidth, 220, arena.floor);
    c.fill(0, 500, kWidth, 3, arena.glow);
    for (int i = 0; i < 13; ++i) {
        const int x = i * 108 - 45;
        c.line(x, 503, x + 68, 720, RGB(52, 58, 65), 1);
    }
    for (int y = 550; y < 720; y += 43) {
        c.line(0, y, kWidth, y, RGB(49, 55, 62), 1);
    }

    const int pulse = static_cast<int>((tick / 8U) % 54U);
    c.fill(0, 496, kWidth, 2, RGB(76, 82, 92));
    c.fill(0, 499, kWidth, 1, arena.glow);
    c.fill(72 + pulse * 5, 480, 72, 2, arena.glow);
    c.text(38, 30, 360, 34, arena.name, arena.glow, 17, true);
    c.text(40, 62, 330, 24, L"PROCEDURAL ARENA // LIVE", kMuted, 10, true);
}

void drawHealthBar(Canvas& c, int x, int y, int width, int health,
                   int maxHealth, COLORREF accent, bool rightAligned)
{
    const int safeMax = std::max(1, maxHealth);
    const int clampedHealth = std::clamp(health, 0, safeMax);
    c.fill(x, y, width, 18, RGB(42, 46, 54));
    const int fillWidth = width * clampedHealth / safeMax;
    if (rightAligned) c.fill(x + width - fillWidth, y, fillWidth, 18, accent);
    else c.fill(x, y, fillWidth, 18, accent);
    c.frame(x, y, width, 18, kWhite, 1);
    c.text(x, y + 22, width, 18,
           number(clampedHealth) + L" / " + number(safeMax), kWhite, 11, true,
           rightAligned ? DT_RIGHT : DT_LEFT);
}

void drawFighter(Canvas& c, std::size_t fighterIndex,
                 const FighterCombatState& state, int floorY,
                 std::uint64_t animationTick, const wchar_t* playerLabel)
{
    const FighterInfo& fighter = kFighters[std::min(fighterIndex, kFighters.size() - 1)];
    const int centerX = std::clamp(state.x, 70, kWidth - 70);
    const int groundY = floorY - std::clamp(state.jump_height, 0, 180);
    const int hipY = groundY - 24;
    const MotionClip clip = motionClipForCombat(
        state.motion, state.attack_action, state.attack_side);
    const std::size_t frames = std::max<std::size_t>(1U, motionFrameCount(clip));
    std::uint64_t phase = animationTick / 4U;
    if (state.attack_elapsed_ticks >= 0) {
        phase = static_cast<std::uint64_t>(state.attack_elapsed_ticks / 4);
    } else if (state.jump_total_ticks > 0) {
        phase = static_cast<std::uint64_t>(state.jump_elapsed_ticks / 3);
    }
    const FighterMotionPose pose = sampleFighterMotion(
        fighterIndex, clip, static_cast<std::size_t>(phase % frames), state.facing);

    const int lean = static_cast<int>(std::lround(pose.body_lean * 0.36F));
    const int bob = static_cast<int>(std::lround(pose.body_bob * 0.45F));
    const int torsoX = centerX + lean;
    const int torsoY = hipY + bob;
    const auto point = [&](MotionPoint p) -> Point {
        return {centerX + static_cast<int>(std::lround(p.x)),
                hipY + static_cast<int>(std::lround(p.y)) + bob};
    };

    c.ellipse(centerX - 38, floorY - 9, 76, 14, RGB(7, 9, 12), RGB(7, 9, 12), 1);

    const Point leftKnee = point(pose.left_knee);
    const Point rightKnee = point(pose.right_knee);
    const Point leftFoot = point(pose.left_foot);
    const Point rightFoot = point(pose.right_foot);
    const Point leftElbow = point(pose.left_elbow);
    const Point rightElbow = point(pose.right_elbow);
    const Point leftHand = point(pose.left_hand);
    const Point rightHand = point(pose.right_hand);

    const Point leftHip{torsoX - 10, torsoY + 1};
    const Point rightHip{torsoX + 10, torsoY + 1};
    const Point leftShoulder{torsoX - 21, torsoY - 54};
    const Point rightShoulder{torsoX + 21, torsoY - 54};

    const auto limb = [&](Point a, Point b, COLORREF color, int width) {
        c.line(a.x, a.y, b.x, b.y, RGB(4, 5, 8), width + 4);
        c.line(a.x, a.y, b.x, b.y, color, width);
    };

    limb(leftHip, leftKnee, fighter.ink, 10);
    limb(leftKnee, leftFoot, fighter.accent, 9);
    limb(rightHip, rightKnee, fighter.ink, 10);
    limb(rightKnee, rightFoot, fighter.accent, 9);

    c.rounded(torsoX - 28, torsoY - 66, 56, 73, 18, fighter.ink, kWhite, 2);
    c.fill(torsoX - 18, torsoY - 60, 36, 7, fighter.accent);
    c.line(torsoX, torsoY - 51, torsoX, torsoY - 8, fighter.accent, 3);

    limb(leftShoulder, leftElbow, fighter.ink, 10);
    limb(leftElbow, leftHand, fighter.accent, 9);
    limb(rightShoulder, rightElbow, fighter.ink, 10);
    limb(rightElbow, rightHand, fighter.accent, 9);

    c.ellipse(leftHand.x - 7, leftHand.y - 7, 14, 14, fighter.accent, kBlack, 2);
    c.ellipse(rightHand.x - 7, rightHand.y - 7, 14, 14, fighter.accent, kBlack, 2);
    c.ellipse(leftFoot.x - 10, leftFoot.y - 5, 20, 10, fighter.accent, kBlack, 2);
    c.ellipse(rightFoot.x - 10, rightFoot.y - 5, 20, 10, fighter.accent, kBlack, 2);

    const int headX = torsoX + static_cast<int>(std::lround(pose.head_tilt * 0.4F));
    const int headY = torsoY - 101;
    c.ellipse(headX - 19, headY - 19, 38, 38, fighter.accent, RGB(4,5,8), 3);
    c.fill(headX - 12, headY - 4, 24, 4, RGB(10, 12, 17));
    c.fill(headX + (state.facing > 0 ? 3 : -9), headY - 5, 4, 3, kWhite);

    if (state.guarding) {
        c.ellipse(centerX - 47, torsoY - 82, 94, 113, RGB(24, 48, 60), kCyan, 2);
        c.fill(centerX - 2, torsoY - 88, 4, 8, kCyan);
    } else if (state.attacking && state.attack_action != CombatAction::Guard) {
        const int sweepX = centerX + state.facing * (state.attack_action == CombatAction::Foot ? 96 : 70);
        const int sweepY = state.attack_action == CombatAction::Foot ? torsoY - 10 : torsoY - 52;
        c.line(centerX + state.facing * 25, sweepY, sweepX, sweepY - 12,
               state.attack_action == CombatAction::Foot ? kOrange : kYellow, 4);
        c.ellipse(sweepX - 5, sweepY - 17, 10, 10, kWhite, kWhite, 1);
    }

    c.text(centerX - 82, headY - 47, 164, 22, fighter.name,
           fighter.accent, 14, true, DT_CENTER);
    c.text(centerX - 70, floorY + 11, 140, 18, playerLabel,
           kWhite, 10, true, DT_CENTER);
}

class Game {
public:
    Game() = default;
    ~Game() = default;

    static LRESULT CALLBACK windowProc(HWND window, UINT message,
                                       WPARAM wParam, LPARAM lParam)
    {
        Game* game = reinterpret_cast<Game*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            game = static_cast<Game*>(create->lpCreateParams);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(game));
            game->window_ = window;
        }
        if (!game) return DefWindowProcW(window, message, wParam, lParam);
        return game->handleMessage(message, wParam, lParam);
    }

private:
    enum class Screen : std::uint8_t { Title, Select, Planner, Fight, Intermission, MatchOver };
    enum class Mode : std::uint8_t { Arcade, Versus };

    HWND window_{};
    BackBuffer backBuffer_;
    Screen screen_ = Screen::Title;
    Mode mode_ = Mode::Arcade;
    int menuChoice_ = 0;
    int playerOneIndex_ = 0;
    int playerTwoIndex_ = 1;
    int arenaIndex_ = 0;
    int cursorOne_ = 0;
    int cursorTwo_ = 0;
    ProceduralCombat::Plan planOne_{};
    ProceduralCombat::Plan planTwo_{};
    std::array<bool, kCombatCellCount> filledOne_{};
    std::array<bool, kCombatCellCount> filledTwo_{};
    bool readyOne_ = false;
    bool readyTwo_ = false;
    bool paused_ = false;
    bool fullscreen_ = false;
    LONG_PTR windowStyle_ = 0;
    WINDOWPLACEMENT windowPlacement_{sizeof(WINDOWPLACEMENT)};
    std::wstring notice_ = L"CHOOSE A MODE";
    ProceduralCombat combat_;
    MatchSeries series_;
    int roundWinner_ = -1;
    std::uint64_t renderTick_ = 0;
    std::uint64_t lastEventSequence_ = 0;
    Clock::time_point lastFrame_ = Clock::now();

    const FighterInfo& fighter(int index) const
    {
        return kFighters[static_cast<std::size_t>(
            std::clamp(index, 0, static_cast<int>(kFighters.size()) - 1))];
    }

    FighterCombatDefinition combatDefinition(int index) const
    {
        const FighterInfo& value = fighter(index);
        return {value.id, value.health, value.hand, value.foot, value.speed, value.guard};
    }

    void initialize()
    {
        if (!backBuffer_.create(window_)) {
            MessageBoxW(window_, L"Could not create the game back buffer.",
                        L"Potreby", MB_ICONERROR | MB_OK);
            PostQuitMessage(1);
            return;
        }
        SetTimer(window_, kTimerId, kTimerIntervalMs, nullptr);
        lastFrame_ = Clock::now();
        render();
    }

    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message) {
        case WM_CREATE:
            initialize();
            return 0;
        case WM_TIMER:
            if (wParam == kTimerId) {
                update();
                render();
                InvalidateRect(window_, nullptr, FALSE);
            }
            return 0;
        case WM_KEYDOWN:
            if ((lParam & (1LL << 30)) == 0) {
                handleKey(wParam);
                render();
                InvalidateRect(window_, nullptr, FALSE);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize.x = 960;
            info->ptMinTrackSize.y = 540;
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            HDC target = BeginPaint(window_, &paint);
            RECT client{};
            GetClientRect(window_, &client);
            if (backBuffer_.dc) backBuffer_.present(target, client);
            else FillRect(target, &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
            EndPaint(window_, &paint);
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window_);
            return 0;
        case WM_DESTROY:
            KillTimer(window_, kTimerId);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window_, message, wParam, lParam);
        }
    }

    void toggleFullscreen()
    {
        if (!window_) return;
        if (!fullscreen_) {
            windowPlacement_.length = sizeof(WINDOWPLACEMENT);
            GetWindowPlacement(window_, &windowPlacement_);
            windowStyle_ = GetWindowLongPtrW(window_, GWL_STYLE);
            SetWindowLongPtrW(window_, GWL_STYLE, windowStyle_ & ~WS_OVERLAPPEDWINDOW);
            MONITORINFO monitor{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST), &monitor);
            SetWindowPos(window_, HWND_TOP,
                monitor.rcMonitor.left, monitor.rcMonitor.top,
                monitor.rcMonitor.right - monitor.rcMonitor.left,
                monitor.rcMonitor.bottom - monitor.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            fullscreen_ = true;
        } else {
            SetWindowLongPtrW(window_, GWL_STYLE, windowStyle_);
            SetWindowPlacement(window_, &windowPlacement_);
            SetWindowPos(window_, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                SWP_FRAMECHANGED);
            fullscreen_ = false;
        }
    }

    void update()
    {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - lastFrame_).count();
        lastFrame_ = now;
        ++renderTick_;
        if (screen_ == Screen::Fight && !paused_) {
            combat_.advance(std::clamp(elapsed, 0.0, 0.25));
            if (combat_.finished()) finishRound();
        }
    }

    void handleKey(WPARAM key)
    {
        if (key == VK_F11) {
            toggleFullscreen();
            return;
        }
        if (key == VK_ESCAPE) {
            if (screen_ == Screen::Title) {
                DestroyWindow(window_);
            } else {
                paused_ = false;
                screen_ = Screen::Title;
                notice_ = L"CHOOSE A MODE";
            }
            return;
        }

        switch (screen_) {
        case Screen::Title: handleTitleKey(key); break;
        case Screen::Select: handleSelectKey(key); break;
        case Screen::Planner: handlePlannerKey(key); break;
        case Screen::Fight: handleFightKey(key); break;
        case Screen::Intermission:
            if (key == VK_RETURN || key == VK_SPACE) beginPlanning();
            break;
        case Screen::MatchOver:
            if (key == VK_RETURN || key == VK_SPACE) screen_ = Screen::Title;
            break;
        }
    }

    void handleTitleKey(WPARAM key)
    {
        if (key == VK_UP || key == 'W') menuChoice_ = (menuChoice_ + 1) % 2;
        if (key == VK_DOWN || key == 'S') menuChoice_ = (menuChoice_ + 1) % 2;
        if (key == VK_RETURN || key == VK_SPACE) {
            mode_ = menuChoice_ == 0 ? Mode::Arcade : Mode::Versus;
            screen_ = Screen::Select;
            updateCpuOpponent();
        }
    }

    void handleSelectKey(WPARAM key)
    {
        if (key == 'A') {
            playerOneIndex_ = (playerOneIndex_ + static_cast<int>(kFighters.size()) - 1) %
                              static_cast<int>(kFighters.size());
            updateCpuOpponent();
        } else if (key == 'D') {
            playerOneIndex_ = (playerOneIndex_ + 1) % static_cast<int>(kFighters.size());
            updateCpuOpponent();
        } else if (mode_ == Mode::Versus && key == VK_LEFT) {
            playerTwoIndex_ = (playerTwoIndex_ + static_cast<int>(kFighters.size()) - 1) %
                              static_cast<int>(kFighters.size());
        } else if (mode_ == Mode::Versus && key == VK_RIGHT) {
            playerTwoIndex_ = (playerTwoIndex_ + 1) % static_cast<int>(kFighters.size());
        } else if (key == VK_RETURN || key == VK_SPACE) {
            series_.reset();
            beginPlanning();
        }
    }

    void updateCpuOpponent()
    {
        if (playerTwoIndex_ == playerOneIndex_) {
            playerTwoIndex_ = (playerOneIndex_ + 7) % static_cast<int>(kFighters.size());
        }
    }

    void handlePlannerKey(WPARAM key)
    {
        if (key == 'Q') cursorOne_ = (cursorOne_ + 7) % 8;
        else if (key == 'E') cursorOne_ = (cursorOne_ + 1) % 8;
        else if (key >= '1' && key <= '8') cursorOne_ = static_cast<int>(key - '1');
        else if (key == 'A' || key == 'S' || key == 'D') {
            setPlanAction(0, actionForKey(key, false));
        } else if (key == VK_RETURN) {
            lockPlan(0);
        } else if (mode_ == Mode::Versus && key == 'U') {
            cursorTwo_ = (cursorTwo_ + 7) % 8;
        } else if (mode_ == Mode::Versus && key == 'O') {
            cursorTwo_ = (cursorTwo_ + 1) % 8;
        } else if (mode_ == Mode::Versus && key >= VK_NUMPAD1 && key <= VK_NUMPAD8) {
            cursorTwo_ = static_cast<int>(key - VK_NUMPAD1);
        } else if (mode_ == Mode::Versus && (key == 'J' || key == 'K' || key == 'L')) {
            setPlanAction(1, actionForKey(key, true));
        } else if (mode_ == Mode::Versus && key == VK_BACK) {
            lockPlan(1);
        }
    }

    void handleFightKey(WPARAM key)
    {
        if (key == 'P' || key == VK_PAUSE) {
            paused_ = !paused_;
        } else if (key == VK_RETURN && paused_) {
            paused_ = false;
        }
    }

    void beginPlanning()
    {
        screen_ = Screen::Planner;
        cursorOne_ = 0;
        cursorTwo_ = 0;
        planOne_.fill(CombatAction::Guard);
        planTwo_.fill(CombatAction::Guard);
        filledOne_.fill(false);
        filledTwo_.fill(false);
        readyOne_ = false;
        readyTwo_ = mode_ == Mode::Arcade;
        paused_ = false;
        notice_ = L"FILL ALL EIGHT CELLS BEFORE LOCKING THE ROUND";
    }

    void setPlanAction(int player, CombatAction action)
    {
        if ((player == 0 && readyOne_) || (player == 1 && readyTwo_)) return;
        auto& plan = player == 0 ? planOne_ : planTwo_;
        auto& filled = player == 0 ? filledOne_ : filledTwo_;
        int& cursor = player == 0 ? cursorOne_ : cursorTwo_;
        plan[static_cast<std::size_t>(cursor)] = action;
        filled[static_cast<std::size_t>(cursor)] = true;
        for (int step = 1; step <= 8; ++step) {
            const int candidate = (cursor + step) % 8;
            if (!filled[static_cast<std::size_t>(candidate)]) {
                cursor = candidate;
                return;
            }
        }
    }

    bool planComplete(int player) const
    {
        const auto& filled = player == 0 ? filledOne_ : filledTwo_;
        return std::all_of(filled.begin(), filled.end(), [](bool value) { return value; });
    }

    void lockPlan(int player)
    {
        if (player == 0) {
            if (readyOne_) return;
            if (!planComplete(0)) {
                notice_ = L"PLAYER 1: EVERY CELL MUST CONTAIN HAND, FOOT OR GUARD";
                return;
            }
            readyOne_ = true;
            notice_ = L"PLAYER 1 PLAN LOCKED";
            if (mode_ == Mode::Arcade) readyTwo_ = true;
        } else {
            if (readyTwo_) return;
            if (!planComplete(1)) {
                notice_ = L"PLAYER 2: EVERY CELL MUST CONTAIN HAND, FOOT OR GUARD";
                return;
            }
            readyTwo_ = true;
            notice_ = L"PLAYER 2 PLAN LOCKED";
        }
        if (readyOne_ && readyTwo_) beginFight();
    }

    void beginFight()
    {
        if (mode_ == Mode::Arcade) {
            planTwo_ = buildCpuPlan(planOne_, playerTwoIndex_, series_.roundNumber());
        }
        arenaIndex_ = (playerOneIndex_ * 3 + playerTwoIndex_ + series_.roundsPlayed()) %
                      static_cast<int>(kArenas.size());

        ProceduralCombatConfig config{};
        config.player_one = combatDefinition(playerOneIndex_);
        config.player_two = combatDefinition(playerTwoIndex_);
        config.arena_width = kWidth;
        config.player_one_start_x = 360;
        config.player_two_start_x = 920;
        config.min_cell_seconds = 5;
        config.max_cell_seconds = 15;
        config.seed = 0x50545242U ^
            (static_cast<std::uint32_t>(playerOneIndex_ + 1) * 0x9E3779B9U) ^
            (static_cast<std::uint32_t>(playerTwoIndex_ + 1) * 0x85EBCA6BU) ^
            static_cast<std::uint32_t>(series_.roundNumber() * 0xC2B2AE35U);
        combat_.start(config, planOne_, planTwo_);
        lastEventSequence_ = 0;
        paused_ = false;
        lastFrame_ = Clock::now();
        screen_ = Screen::Fight;
    }

    void finishRound()
    {
        if (screen_ != Screen::Fight) return;
        roundWinner_ = combat_.winner();
        series_.completeRound(roundWinner_);
        screen_ = series_.finished() ? Screen::MatchOver : Screen::Intermission;
        paused_ = false;
        if (roundWinner_ == 0) notice_ = L"PLAYER 1 TAKES THE ROUND";
        else if (roundWinner_ == 1) notice_ = L"PLAYER 2 TAKES THE ROUND";
        else notice_ = L"ROUND DRAW";
    }

    void drawPanel(Canvas& c, int x, int y, int width, int height,
                   const std::wstring& title, COLORREF accent)
    {
        c.rounded(x + 5, y + 6, width, height, 12, RGB(4, 5, 8), RGB(4, 5, 8));
        c.rounded(x, y, width, height, 12, kPanel, RGB(64, 71, 82), 1);
        c.fill(x + 2, y + 2, width - 4, 4, accent);
        c.text(x + 18, y + 13, width - 36, 28, title, accent, 16, true);
    }

    void drawArenaCard(Canvas& c, int x, int y, int index, bool selected)
    {
        const int row = index / 6;
        const int column = index % 6;
        const int width = 184;
        const int height = 43;
        const int left = x + column * 193;
        const int top = y + row * 51;
        const COLORREF edge = selected ? kYellow : RGB(64, 70, 80);
        const COLORREF fillColor = selected ? RGB(39, 39, 28) : kPanel;
        c.rounded(left, top, width, height, 6, fillColor, edge, selected ? 3 : 1);
        c.text(left + 9, top + 3, width - 18, 18,
               number(index + 1) + L"  " + fighter(index).name, kWhite, 12, true);
        c.text(left + 9, top + 21, width - 18, 16, fighter(index).title,
               selected ? kYellow : kMuted, 8, true);
    }

    void drawTitle(Canvas& c)
    {
        drawStage(c, 5, renderTick_);
        c.fill(0, 0, kWidth, kHeight, RGB(5, 7, 11));
        c.fill(0, 0, kWidth, 7, kYellow);
        c.text(96, 118, 1080, 104, L"POTREBY", kWhite, 76, true);
        c.text(102, 220, 1000, 40, L"PLAN EIGHT. CONTROL THE FIGHT.", kYellow, 22, true);
        c.text(104, 273, 950, 28,
               L"A deterministic 2D arcade fighter built around tactical round plans.",
               kMuted, 14, false);

        drawPanel(c, 102, 354, 520, 218, L"SELECT YOUR MATCH", kYellow);
        const std::array<std::wstring, 2> labels{{
            L"ARCADE  //  PLAYER VS ADAPTIVE CPU",
            L"VERSUS  //  LOCAL TWO-PLAYER"
        }};
        for (int i = 0; i < 2; ++i) {
            const int y = 412 + i * 68;
            const bool selected = menuChoice_ == i;
            c.rounded(126, y, 470, 48, 7,
                      selected ? RGB(49, 46, 20) : kPanelRaised,
                      selected ? kYellow : RGB(67, 73, 82), selected ? 2 : 1);
            c.text(144, y + 2, 430, 43,
                   (selected ? L">  " : L"   ") + labels[static_cast<std::size_t>(i)],
                   selected ? kYellow : kWhite, 14, true);
        }
        c.text(103, 632, 1070, 26,
               L"W / S  SELECT MODE     ENTER  CONFIRM     F11  FULLSCREEN     ESC  EXIT",
               kMuted, 12, true);
        c.text(104, 674, 720, 18, L"29 FIGHTERS  /  9 ARENAS  /  8-CELL COMBAT ENGINE",
               RGB(105, 114, 126), 10, true);
    }

    void drawSelect(Canvas& c)
    {
        drawStage(c, 1, renderTick_);
        c.fill(0, 0, kWidth, 7, kYellow);
        c.text(62, 44, 900, 48, L"CHOOSE YOUR FIGHTERS", kWhite, 32, true);
        c.text(64, 95, 880, 24,
               mode_ == Mode::Arcade ? L"ARCADE // PLAYER 1 VS CPU" : L"VERSUS // LOCAL TWO-PLAYER",
               kYellow, 13, true);

        drawPanel(c, 62, 143, 1155, 358, L"ROSTER // 29 SELECTABLE FIGHTERS", kYellow);
        for (int i = 0; i < 29; ++i) {
            const int row = i / 6;
            const int column = i % 6;
            const int left = 82 + column * 188;
            const int top = 197 + row * 54;
            const bool first = i == playerOneIndex_;
            const bool second = mode_ == Mode::Versus && i == playerTwoIndex_;
            const COLORREF edge = first ? kYellow : (second ? kCyan : RGB(65,72,82));
            const COLORREF surface = first ? RGB(49,45,18) :
                (second ? RGB(18,43,49) : kPanelRaised);
            c.rounded(left, top, 176, 45, 6, surface, edge, first || second ? 3 : 1);
            c.text(left + 10, top + 3, 156, 20,
                   fighter(i).name, first ? kYellow : (second ? kCyan : kWhite),
                   13, true);
            c.text(left + 10, top + 23, 156, 16, fighter(i).title,
                   kMuted, 8, true);
            if (first) c.text(left + 140, top + 3, 26, 16, L"P1", kYellow, 9, true, DT_RIGHT);
            if (second) c.text(left + 140, top + 22, 26, 16, L"P2", kCyan, 9, true, DT_RIGHT);
        }

        drawPanel(c, 62, 524, 550, 112, L"PLAYER 1", kYellow);
        drawPanel(c, 668, 524, 550, 112,
                  mode_ == Mode::Arcade ? L"CPU OPPONENT" : L"PLAYER 2",
                  mode_ == Mode::Arcade ? kCyan : kWhite);
        c.text(84, 565, 500, 26, fighter(playerOneIndex_).name, kYellow, 22, true);
        c.text(84, 594, 500, 19, fighter(playerOneIndex_).title, kMuted, 11, true);
        c.text(690, 565, 500, 26, fighter(playerTwoIndex_).name, kCyan, 22, true);
        c.text(690, 594, 500, 19, fighter(playerTwoIndex_).title, kMuted, 11, true);
        c.text(65, 657, 1140, 24,
               mode_ == Mode::Arcade
                 ? L"A / D  CHANGE FIGHTER     ENTER  CONTINUE     ESC  BACK"
                 : L"P1: A / D     P2: LEFT / RIGHT     ENTER  CONTINUE     ESC  BACK",
               kWhite, 12, true);
    }

    void drawPlanPanel(Canvas& c, int player, int x, int y)
    {
        const bool first = player == 0;
        const auto& plan = first ? planOne_ : planTwo_;
        const auto& filled = first ? filledOne_ : filledTwo_;
        const int cursor = first ? cursorOne_ : cursorTwo_;
        const bool ready = first ? readyOne_ : readyTwo_;
        const COLORREF accent = first ? kYellow : kCyan;
        drawPanel(c, x, y, 550, 360,
                  first ? L"PLAYER 1 // LOCKED PLAN" : L"PLAYER 2 // LOCKED PLAN",
                  ready ? kGreen : accent);

        for (int slot = 0; slot < 8; ++slot) {
            const int row = slot / 4;
            const int column = slot % 4;
            const int left = x + 22 + column * 127;
            const int top = y + 58 + row * 122;
            const bool selected = cursor == slot && !ready;
            const bool assigned = filled[static_cast<std::size_t>(slot)];
            const COLORREF edge = selected ? kYellow :
                (assigned ? actionColor(plan[static_cast<std::size_t>(slot)]) : RGB(74,81,91));
            c.rounded(left, top, 113, 102, 8,
                     selected ? RGB(42,40,26) : RGB(24,28,35),
                     edge, selected ? 3 : 1);
            c.text(left + 10, top + 8, 92, 18,
                   L"CELL " + number(slot + 1), kMuted, 10, true);
            if (assigned) {
                const CombatAction action = plan[static_cast<std::size_t>(slot)];
                c.text(left + 8, top + 31, 97, 34,
                       action == CombatAction::Hand ? L"H" :
                       (action == CombatAction::Foot ? L"F" : L"G"),
                       actionColor(action), 28, true, DT_CENTER);
                c.text(left + 8, top + 69, 97, 20,
                       actionLabel(action), kWhite, 10, true, DT_CENTER);
            } else {
                c.text(left + 8, top + 41, 97, 28, L"—", RGB(98,106,117), 22, true, DT_CENTER);
                c.text(left + 8, top + 72, 97, 17, L"EMPTY", kMuted, 8, true, DT_CENTER);
            }
        }
        const int filledCount = static_cast<int>(std::count(filled.begin(), filled.end(), true));
        c.text(x + 22, y + 318, 300, 24,
               L"CELLS FILLED  " + number(filledCount) + L" / 8",
               ready ? kGreen : kWhite, 12, true);
        c.text(x + 330, y + 318, 190, 24,
               ready ? L"PLAN SEALED" : L"NOT LOCKED",
               ready ? kGreen : kMuted, 10, true, DT_RIGHT);
    }

    void drawPlanner(Canvas& c)
    {
        drawStage(c, arenaIndex_, renderTick_);
        c.fill(0, 0, kWidth, 7, kYellow);
        c.text(60, 28, 900, 44,
               L"ROUND " + number(series_.roundNumber()) + L" / 3  //  PLAN PHASE",
               kWhite, 27, true);
        c.text(62, 78, 1100, 23,
               L"LOCK EIGHT ACTIONS. THE ROUND RESOLVES AUTOMATICALLY AT 60 HZ.",
               kYellow, 12, true);

        drawPlanPanel(c, 0, 62, 130);
        if (mode_ == Mode::Versus) {
            drawPlanPanel(c, 1, 668, 130);
        } else {
            drawPanel(c, 668, 130, 550, 360, L"CPU // ADAPTIVE TACTICAL PLAN", kCyan);
            c.text(700, 212, 480, 34, L"OPPONENT PLAN IS GENERATED", kWhite, 18, true);
            c.text(700, 247, 480, 30, L"AFTER PLAYER 1 LOCKS ALL 8 CELLS.", kWhite, 18, true);
            c.text(700, 308, 480, 22, L"CPU READS REPETITION AND DEFENSIVE", kMuted, 12, true);
            c.text(700, 332, 480, 22, L"CHOICES TO BUILD A COUNTER-PLAN.", kMuted, 12, true);
            c.text(700, 401, 480, 24, L"NO REAL-TIME ATTACK INPUT", kCyan, 13, true);
        }

        c.text(64, 526, 1145, 24, notice_, kYellow, 12, true);
        c.text(64, 565, 560, 22,
               L"P1: Q / E SLOT    A HAND    S FOOT    D GUARD    ENTER LOCK",
               kWhite, 10, true);
        c.text(64, 590, 560, 22,
               L"1–8 SELECT A CELL DIRECTLY",
               kMuted, 10, true);
        if (mode_ == Mode::Versus) {
            c.text(668, 565, 550, 22,
                   L"P2: U / O SLOT    J HAND    K FOOT    L GUARD",
                   kWhite, 10, true);
            c.text(668, 590, 550, 22,
                   L"NUMPAD 1–8 SELECT    BACKSPACE LOCK",
                   kMuted, 10, true);
        } else {
            c.text(668, 565, 550, 22,
                   L"THE CPU COMMITS ITS PLAN WHEN P1 LOCKS.",
                   kCyan, 10, true);
            c.text(668, 590, 550, 22,
                   L"THEN BOTH PLANS RESOLVE WITHOUT MANUAL MOVEMENT.",
                   kMuted, 10, true);
        }
        c.text(64, 666, 1150, 18,
               L"THREE ACTIONS ONLY: HAND / FOOT / GUARD     ESC  RETURN TO TITLE",
               kMuted, 10, true);
    }

    void drawCombat(Canvas& c)
    {
        drawStage(c, arenaIndex_, renderTick_);
        const auto& first = combat_.player_one();
        const auto& second = combat_.player_two();
        const FighterInfo& one = fighter(playerOneIndex_);
        const FighterInfo& two = fighter(playerTwoIndex_);

        c.fill(0, 0, kWidth, 120, RGB(7, 9, 13));
        c.fill(0, 0, kWidth, 5, kYellow);
        c.text(38, 17, 260, 23, L"P1  //  " + std::wstring(one.name), kYellow, 14, true);
        c.text(982, 17, 260, 23, std::wstring(mode_ == Mode::Arcade ? L"CPU  //  " : L"P2  //  ") + two.name,
               kCyan, 14, true, DT_RIGHT);
        drawHealthBar(c, 38, 48, 478, first.health, one.health, kYellow, false);
        drawHealthBar(c, 764, 48, 478, second.health, two.health, kCyan, true);
        c.text(550, 26, 180, 26,
               L"ROUND " + number(series_.roundNumber()) + L" / 3",
               kWhite, 17, true, DT_CENTER);
        c.text(550, 56, 180, 20,
               number(series_.wins(0)) + L"  :  " + number(series_.wins(1)),
               kYellow, 13, true, DT_CENTER);

        drawFighter(c, static_cast<std::size_t>(playerOneIndex_), first,
                    kFloorY, renderTick_, L"PLAYER 1");
        drawFighter(c, static_cast<std::size_t>(playerTwoIndex_), second,
                    kFloorY, renderTick_, mode_ == Mode::Arcade ? L"CPU" : L"PLAYER 2");

        c.rounded(46, 592, 1188, 100, 10, RGB(7, 9, 13), RGB(79, 86, 96), 1);
        const int cell = std::clamp(combat_.current_cell(), 0, 7);
        c.text(66, 605, 170, 25, L"CELL " + number(cell + 1) + L" / 8",
               kYellow, 15, true);
        c.text(66, 636, 168, 20,
               std::wstring(L"P1  ") + actionLabel(planOne_[static_cast<std::size_t>(cell)]),
               kWhite, 11, true);
        c.text(66, 659, 168, 20,
               std::wstring(L"P2  ") + actionLabel(planTwo_[static_cast<std::size_t>(cell)]),
               kCyan, 11, true);

        const int barX = 270;
        const int barY = 611;
        const int barWidth = 570;
        const int duration = std::max(1, combat_.current_cell_duration_ticks());
        const int elapsed = std::clamp(combat_.current_cell_elapsed_ticks(), 0, duration);
        c.fill(barX, barY, barWidth, 13, RGB(46, 51, 59));
        c.fill(barX, barY, barWidth * elapsed / duration, 13, kYellow);
        c.frame(barX, barY, barWidth, 13, RGB(130, 139, 150), 1);
        c.text(barX, 635, barWidth, 18,
               L"PROCEDURE " + number(std::clamp(combat_.current_procedure() + 1, 1, 15)) +
               L" / 15     " + number((duration - elapsed) / kCombatTicksPerSecond) + L"S LEFT",
               kWhite, 10, true);
        c.text(870, 606, 335, 20, L"EVENT FEED", kMuted, 9, true);
        const CombatEvent* event = combat_.latest_event();
        if (event) {
            c.text(870, 628, 335, 30, widen(event->message), kWhite, 11, true);
            lastEventSequence_ = event->sequence;
        } else {
            c.text(870, 628, 335, 30, L"WAITING FOR FIRST CONTACT", kMuted, 10, true);
        }
        c.text(870, 662, 335, 18,
               paused_ ? L"PAUSED  //  ENTER TO RESUME" : L"P  PAUSE     F11  FULLSCREEN",
               paused_ ? kYellow : kMuted, 9, true, DT_RIGHT);

        if (paused_) {
            c.fill(0, 0, kWidth, kHeight, RGB(5, 7, 10));
            c.rounded(420, 260, 440, 150, 14, kPanel, kYellow, 2);
            c.text(440, 284, 400, 48, L"PAUSED", kYellow, 36, true, DT_CENTER);
            c.text(440, 344, 400, 28, L"PRESS ENTER TO RESUME", kWhite, 13, true, DT_CENTER);
        }
    }

    void drawIntermission(Canvas& c)
    {
        drawStage(c, arenaIndex_, renderTick_);
        c.fill(0, 0, kWidth, kHeight, RGB(5, 7, 11));
        c.fill(0, 0, kWidth, 7, kYellow);
        c.text(90, 105, 1100, 60, L"ROUND COMPLETE", kWhite, 42, true);
        c.text(94, 173, 1100, 28, notice_, roundWinner_ < 0 ? kMuted :
               (roundWinner_ == 0 ? kYellow : kCyan), 16, true);
        drawPanel(c, 310, 270, 660, 212, L"MATCH SCORE // FIRST TO TWO", kYellow);
        c.text(350, 335, 260, 54, L"P1  " + number(series_.wins(0)),
               kYellow, 36, true, DT_CENTER);
        c.text(670, 335, 260, 54, L"P2  " + number(series_.wins(1)),
               kCyan, 36, true, DT_CENTER);
        c.text(350, 405, 580, 26,
               L"ROUND " + number(series_.roundsPlayed()) + L" OF 3 RESOLVED",
               kWhite, 13, true, DT_CENTER);
        c.text(94, 568, 1090, 28,
               L"ENTER  PLAN THE NEXT ROUND     ESC  RETURN TO TITLE",
               kYellow, 14, true, DT_CENTER);
    }

    void drawMatchOver(Canvas& c)
    {
        drawStage(c, arenaIndex_, renderTick_);
        c.fill(0, 0, kWidth, kHeight, RGB(5, 7, 11));
        c.fill(0, 0, kWidth, 7, kYellow);
        const int winner = series_.winner();
        const std::wstring title = winner < 0 ? L"MATCH DRAW" :
            (winner == 0 ? L"PLAYER 1 WINS" : (mode_ == Mode::Arcade ? L"CPU WINS" : L"PLAYER 2 WINS"));
        const COLORREF accent = winner < 0 ? kWhite : (winner == 0 ? kYellow : kCyan);
        c.text(80, 150, 1120, 74, title, accent, 54, true, DT_CENTER);
        c.text(80, 247, 1120, 30, L"POTREBY // THREE-ROUND ARCADE SERIES", kWhite, 16, true, DT_CENTER);
        drawPanel(c, 310, 330, 660, 148, L"FINAL SCORE", accent);
        c.text(360, 383, 250, 55, L"P1  " + number(series_.wins(0)),
               kYellow, 34, true, DT_CENTER);
        c.text(670, 383, 250, 55, L"P2  " + number(series_.wins(1)),
               kCyan, 34, true, DT_CENTER);
        c.text(80, 564, 1120, 28, L"ENTER  BACK TO TITLE     ESC  EXIT",
               kMuted, 13, true, DT_CENTER);
    }

    void render()
    {
        if (!backBuffer_.canvas) return;
        Canvas& c = *backBuffer_.canvas;
        switch (screen_) {
        case Screen::Title: drawTitle(c); break;
        case Screen::Select: drawSelect(c); break;
        case Screen::Planner: drawPlanner(c); break;
        case Screen::Fight: drawCombat(c); break;
        case Screen::Intermission: drawIntermission(c); break;
        case Screen::MatchOver: drawMatchOver(c); break;
        }
    }
};

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    SetProcessDPIAware();

    const wchar_t* className = L"PotrebyWin32ArcadeWindow";
    WNDCLASSW windowClass{};
    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    windowClass.lpfnWndProc = Game::windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    windowClass.lpszClassName = className;

    if (!RegisterClassW(&windowClass)) {
        MessageBoxW(nullptr, L"Could not register the Potreby window class.",
                    L"Potreby", MB_ICONERROR | MB_OK);
        return 1;
    }

    constexpr DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT bounds{0, 0, kWidth, kHeight};
    AdjustWindowRect(&bounds, style, FALSE);

    Game game;
    HWND window = CreateWindowExW(
        0, className, L"Potreby // Tactical Arcade Fighter",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        bounds.right - bounds.left, bounds.bottom - bounds.top,
        nullptr, nullptr, instance, &game);
    if (!window) {
        MessageBoxW(nullptr, L"Could not create the Potreby game window.",
                    L"Potreby", MB_ICONERROR | MB_OK);
        return 1;
    }

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
