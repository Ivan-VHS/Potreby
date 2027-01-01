// Potreby Windows Edition — native Win32 / GDI+ host for the shared deterministic combat core.
// The match is planned, not directly controlled: each side commits eight Hand / Foot / Guard cells.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "fighter_motion.hpp"
#include "presentation_theme.hpp"
#include "procedural_combat.hpp"

namespace potreby::windows_host {
using namespace Gdiplus;
using Color = potreby::Color;

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr wchar_t kWindowClass[] = L"PotrebyNativeWindowsHost";
constexpr wchar_t kWindowTitle[] = L"Potreby | Tactical Arcade Fighter";
constexpr UINT_PTR kFrameTimer = 1;
constexpr UINT kFrameIntervalMs = 16;

struct FighterInfo {
    const char* name;
    const char* title;
    const char* archetype;
    int health;
    int hand;
    int foot;
    int speed;
    int guard;
    Color ink;
    Color accent;
};

constexpr std::array<FighterInfo, 29> kFighters{{
    {"VAYN", "THE YELLOW STANDARD", "COUNTER BOXER", 1000, 68, 82, 7, 100, {22,24,29}, {255,230,0}},
    {"MORVA", "THE VIOLET SHIFT", "TRICKSTER / CONTROL", 960, 62, 85, 8, 98, {34,28,52}, {177,145,255}},
    {"KAIRO", "THE GLASS CANNON", "TECHNICAL / FEINT", 940, 74, 67, 7, 92, {30,44,62}, {94,165,230}},
    {"VYRA", "THE BLUE GUARD", "ARMORED DEFENDER", 980, 66, 78, 8, 95, {26,44,63}, {80,170,255}},
    {"RUNE", "THE IRON PROTOCOL", "HEAVY / ZONER", 1080, 78, 70, 4, 110, {45,50,56}, {255,220,44}},
    {"BRIX", "THE GOLDEN GRIN", "POWER / GRAPPLER", 1030, 75, 72, 5, 102, {49,31,26}, {255,181,64}},
    {"SHADE", "THE BLACK VEIL", "EVASIVE / AMBUSH", 930, 70, 83, 8, 86, {20,18,34}, {177,145,255}},
    {"KREO", "THE NIGHT SKETCH", "TRICK / DISRUPTION", 1010, 80, 62, 5, 108, {25,29,38}, {210,220,248}},
    {"VEXA", "THE CLEAN ANSWER", "COUNTER / JUST-GUARD", 970, 73, 79, 7, 105, {38,31,31}, {255,211,75}},
    {"LYRA", "THE SIDEWIND", "AGILE / ANGLE-BREAKER", 945, 60, 82, 9, 88, {56,45,35}, {221,194,136}},
    {"MARZ", "THE RED CIRCUIT", "PRESSURE / TECHNICIAN", 950, 78, 68, 7, 92, {38,32,43}, {245,129,79}},
    {"NYX", "THE SILENT EDGE", "MID-RANGE / PUNISH", 980, 71, 84, 8, 94, {28,27,33}, {187,180,205}},
    {"BORO", "THE LAST SIP", "HEAVY / ENDURANCE", 1080, 82, 66, 4, 108, {235,238,240}, {255,230,0}},
    {"MAKO", "THE PINK MIRAGE", "RUSHDOWN / MIX-UP", 930, 76, 78, 9, 88, {37,26,45}, {244,80,188}},
    {"GRIP", "THE IRON GRAPPLER", "COUNTER GRAPPLER", 1060, 82, 78, 6, 101, {29,44,64}, {232,73,55}},
    {"DUKA", "THE QUICK WING", "AGILE / RUSHDOWN", 950, 64, 84, 9, 91, {42,35,25}, {255,202,48}},
    {"KLO", "THE TACTICAL MIND", "TECHNICAL / TRAP", 970, 76, 70, 6, 104, {50,43,34}, {191,151,95}},
    {"ILIX", "THE BLUE VECTOR", "AGILE / PRECISION", 955, 70, 87, 9, 90, {28,55,82}, {91,169,235}},
    {"HELIX", "THE STEEL WALL", "HEAVY / ARMORED", 1130, 86, 72, 3, 118, {64,70,77}, {230,190,74}},
    {"BRUT", "THE BIG IMPACT", "POWER / HEAVY BRAWLER", 1100, 88, 68, 4, 106, {48,32,26}, {244,164,55}},
    {"VANTA", "THE VIOLET HUNT", "EVASIVE / AMBUSH", 930, 73, 86, 9, 89, {42,29,55}, {179,111,231}},
    {"NULL", "THE QUIET END", "DEFENSIVE / PUNISH", 1010, 66, 77, 5, 120, {24,25,31}, {177,184,194}},
    {"SAINT", "THE GOLDEN FORM", "BALANCED / CHAIN", 975, 76, 80, 8, 97, {45,37,29}, {200,184,112}},
    {"FRAY", "THE BREAKING POINT", "COUNTER / RECOVERY", 940, 67, 84, 9, 90, {54,39,42}, {224,123,154}},
    {"LUX", "THE CIRCUIT SPARK", "TECHNICAL / RHYTHM", 960, 79, 74, 8, 94, {31,47,51}, {88,193,191}},
    {"KLYRA", "THE PURPLE THREAD", "CONTROL / MID-RANGE", 955, 72, 86, 7, 98, {49,34,64}, {172,132,218}},
    {"TORQ", "THE WORKSHOP BRUTE", "HEAVY / UTILITY", 1090, 84, 71, 4, 110, {46,47,42}, {225,190,74}},
    {"RIOT", "THE PINK RIOT", "RUSHDOWN / MIX-UP", 935, 81, 76, 9, 88, {61,34,53}, {232,91,166}},
    {"OXIDE", "THE TOXIC VEIL", "CONTROL / DEBUFF", 985, 74, 82, 6, 104, {31,49,37}, {119,177,92}}
}};

struct ArenaInfo {
    const char* name;
    const char* mood;
    Color sky;
    Color floor;
    Color glow;
};

constexpr std::array<ArenaInfo, 9> kArenas{{
    {"FACTORY YARD", "INDUSTRIAL / NIGHT", {18,22,28}, {28,32,38}, {255,230,0}},
    {"NIGHT BRIDGE", "CITY / NIGHT", {18,24,40}, {28,34,52}, {177,145,255}},
    {"ARCADE HALL", "CITY / INDOOR", {12,28,32}, {22,42,46}, {65,225,224}},
    {"HARBOR CRANE", "HARBOR / DUSK", {30,38,46}, {48,47,48}, {255,185,92}},
    {"UNDERGROUND RING", "UNDERGROUND", {26,24,29}, {40,36,42}, {240,240,232}},
    {"TOWER ROOFTOP", "ROOFTOP / WIND", {27,32,48}, {38,43,60}, {255,230,0}},
    {"NEON DOCK", "HARBOR / RAIN", {15,25,36}, {27,39,54}, {90,170,255}},
    {"16-BIT ROOFTOP", "ARCADE / NIGHT", {26,21,43}, {42,33,63}, {177,145,255}},
    {"METRO DEPOT", "METRO / LATE", {21,27,33}, {34,40,46}, {255,230,0}}
}};

enum class Screen { Title, Select, Plan, Fight, RoundBreak, Result };
enum class MatchMode { Arcade, Versus };

struct Particle {
    float x = 0.0F;
    float y = 0.0F;
    float vx = 0.0F;
    float vy = 0.0F;
    float life = 0.0F;
    float size = 3.0F;
    Color color{255,230,0};
};

struct Rect {
    float x;
    float y;
    float w;
    float h;
};

[[nodiscard]] Gdiplus::Color gdip(Color color, BYTE alpha = 255) noexcept
{
    return Gdiplus::Color(alpha, static_cast<BYTE>(std::clamp(color.r, 0, 255)),
        static_cast<BYTE>(std::clamp(color.g, 0, 255)),
        static_cast<BYTE>(std::clamp(color.b, 0, 255)));
}

[[nodiscard]] std::wstring widen(std::string_view value)
{
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (length <= 0) return std::wstring(value.begin(), value.end());
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), length);
    return result;
}

[[nodiscard]] bool inside(const Rect& rect, float x, float y) noexcept
{
    return x >= rect.x && y >= rect.y && x <= rect.x + rect.w && y <= rect.y + rect.h;
}

[[nodiscard]] CombatAction counterTo(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return CombatAction::Guard;
    case CombatAction::Foot: return CombatAction::Hand;
    case CombatAction::Guard: return CombatAction::Foot;
    }
    return CombatAction::Guard;
}

class App {
public:
    ~App()
    {
        unloadAtlases();
    }

    int run(HINSTANCE instance, int showCommand)
    {
        GdiplusStartupInput startupInput;
        if (GdiplusStartup(&gdiplusToken_, &startupInput, nullptr) != Ok) return 2;
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        windowClass.lpfnWndProc = &App::windowProc;
        windowClass.hInstance = instance;
        windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        windowClass.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
        windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        windowClass.lpszClassName = kWindowClass;
        if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            GdiplusShutdown(gdiplusToken_);
            return 3;
        }

        RECT frame{0, 0, kWidth, kHeight};
        AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0);
        hwnd_ = CreateWindowExW(0, kWindowClass, kWindowTitle,
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
            frame.right - frame.left, frame.bottom - frame.top,
            nullptr, nullptr, instance, this);
        if (!hwnd_) {
            GdiplusShutdown(gdiplusToken_);
            return 4;
        }

        loadAtlases();
        loadProfile();
        lastFrame_ = Clock::now();
        SetTimer(hwnd_, kFrameTimer, kFrameIntervalMs, nullptr);
        ShowWindow(hwnd_, showCommand);
        UpdateWindow(hwnd_);

        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        unloadAtlases();
        GdiplusShutdown(gdiplusToken_);
        gdiplusToken_ = 0;
        return static_cast<int>(message.wParam);
    }

private:
    using Clock = std::chrono::steady_clock;

    HWND hwnd_ = nullptr;
    ULONG_PTR gdiplusToken_ = 0;
    Screen screen_ = Screen::Title;
    MatchMode mode_ = MatchMode::Arcade;
    int fighters_[2]{0, 1};
    int arena_ = 0;
    int activePlanner_ = 0;
    int selectedCell_ = 0;
    int round_ = 1;
    int roundWins_[2]{0, 0};
    int drawnRounds_ = 0;
    bool paused_ = false;
    bool roundSettled_ = false;
    bool profileSaved_ = false;
    std::array<CombatAction, kCombatCellCount> plans_[2]{};
    std::array<bool, kCombatCellCount> planFilled_[2]{};
    ProceduralCombat combat_;
    std::uint64_t matchSeed_ = 0x50545242u;
    std::uint64_t simulationTicks_ = 0;
    std::uint64_t lastEventSequence_ = 0;
    Clock::time_point lastFrame_{};
    float visualClock_ = 0.0F;
    float hitFlash_ = 0.0F;
    float cameraShake_ = 0.0F;
    int profileWins_ = 0;
    int profileLosses_ = 0;
    std::filesystem::path profileDirectory_;
    Bitmap* portraitAtlas_ = nullptr;
    Bitmap* combatAtlas_ = nullptr;
    std::vector<Particle> particles_;
    std::vector<std::string> eventLog_;

    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = static_cast<App*>(create->lpCreateParams);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            app->hwnd_ = window;
        }
        return app ? app->handleMessage(message, wParam, lParam)
                   : DefWindowProcW(window, message, wParam, lParam);
    }

    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_TIMER:
            if (wParam == kFrameTimer) {
                tick();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            SetCapture(hwnd_);
            const auto point = toLogical(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            mouseDown(point.first, point.second);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }
        case WM_LBUTTONUP:
            ReleaseCapture();
            return 0;
        case WM_KEYDOWN:
            keyDown(wParam);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(hwnd_, &paint);
            RECT client{};
            GetClientRect(hwnd_, &client);
            {
                Graphics graphics(dc);
                graphics.SetSmoothingMode(SmoothingModeAntiAlias);
                graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
                graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                graphics.Clear(gdip({5, 8, 13}));

                const float scaleX = static_cast<float>(client.right - client.left) / static_cast<float>(kWidth);
                const float scaleY = static_cast<float>(client.bottom - client.top) / static_cast<float>(kHeight);
                const float scale = std::max(0.1F, std::min(scaleX, scaleY));
                const float offsetX = (static_cast<float>(client.right - client.left) - kWidth * scale) * 0.5F;
                const float offsetY = (static_cast<float>(client.bottom - client.top) - kHeight * scale) * 0.5F;
                Matrix transform(scale, 0.0F, 0.0F, scale, offsetX, offsetY);
                graphics.SetTransform(&transform);
                render(graphics);
            }
            EndPaint(hwnd_, &paint);
            return 0;
        }
        case WM_DPICHANGED: {
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(hwnd_, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left, suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd_, kFrameTimer);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd_, message, wParam, lParam);
        }
    }

    [[nodiscard]] std::pair<float, float> toLogical(int x, int y) const noexcept
    {
        RECT client{};
        GetClientRect(hwnd_, &client);
        const float sx = static_cast<float>(client.right) / static_cast<float>(kWidth);
        const float sy = static_cast<float>(client.bottom) / static_cast<float>(kHeight);
        const float scale = std::max(0.1F, std::min(sx, sy));
        const float ox = (static_cast<float>(client.right) - kWidth * scale) * 0.5F;
        const float oy = (static_cast<float>(client.bottom) - kHeight * scale) * 0.5F;
        return {(static_cast<float>(x) - ox) / scale, (static_cast<float>(y) - oy) / scale};
    }

    [[nodiscard]] std::filesystem::path executableDirectory() const
    {
        std::wstring buffer(32768, L'\0');
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(),
            static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size()) return std::filesystem::current_path();
        buffer.resize(length);
        return std::filesystem::path(buffer).parent_path();
    }

    void unloadAtlases() noexcept
    {
        delete portraitAtlas_;
        delete combatAtlas_;
        portraitAtlas_ = nullptr;
        combatAtlas_ = nullptr;
    }

    void loadAtlases()
    {
        std::filesystem::path directory = executableDirectory() / L"assets" / L"fighters";
#ifdef POTREBY_ASSET_DIR
        if (!std::filesystem::exists(directory / L"fighters_atlas.png"))
            directory = std::filesystem::path(POTREBY_ASSET_DIR);
#endif
        const auto load = [](const std::filesystem::path& path) -> Bitmap* {
            std::error_code fileError;
            if (!std::filesystem::is_regular_file(path, fileError) || fileError) return nullptr;
            auto* bitmap = new Bitmap(path.c_str());
            if (bitmap->GetLastStatus() != Ok) {
                delete bitmap;
                return nullptr;
            }
            return bitmap;
        };
        portraitAtlas_ = load(directory / L"fighters_atlas.png");
        combatAtlas_ = load(directory / L"combat_pose_atlas.png");
    }

    void loadProfile()
    {
        wchar_t localAppData[32768]{};
        const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA",
            localAppData, static_cast<DWORD>(std::size(localAppData)));
        if (length > 0 && length < std::size(localAppData))
            profileDirectory_ = std::filesystem::path(localAppData) / L"Potreby";
        else
            profileDirectory_ = executableDirectory() / L"profile";

        std::error_code error;
        std::filesystem::create_directories(profileDirectory_, error);
        std::ifstream input(profileDirectory_ / L"profile.dat");
        if (input) {
            int wins = 0;
            int losses = 0;
            if (input >> wins >> losses && wins >= 0 && losses >= 0) {
                profileWins_ = wins;
                profileLosses_ = losses;
            }
        }
    }

    void saveProfileAndMatch()
    {
        if (profileSaved_) return;
        profileSaved_ = true;
        if (roundWins_[0] > roundWins_[1]) ++profileWins_;
        else if (roundWins_[1] > roundWins_[0]) ++profileLosses_;

        std::error_code error;
        std::filesystem::create_directories(profileDirectory_, error);
        if (error) return;

        const auto profileTemp = profileDirectory_ / L"profile.dat.tmp";
        {
            std::ofstream output(profileTemp, std::ios::trunc);
            if (output) output << profileWins_ << ' ' << profileLosses_ << '\n';
        }
        MoveFileExW(profileTemp.c_str(), (profileDirectory_ / L"profile.dat").c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);

        const auto matchTemp = profileDirectory_ / L"last_match.log.tmp";
        {
            std::ofstream output(matchTemp, std::ios::trunc);
            if (output) {
                output << "potreby.windows.match.v1\n";
                output << kFighters[static_cast<std::size_t>(fighters_[0])].name << " vs "
                       << kFighters[static_cast<std::size_t>(fighters_[1])].name << '\n';
                output << kArenas[static_cast<std::size_t>(arena_)].name << '\n';
                output << "seed=" << matchSeed_ << '\n';
                output << "score=" << roundWins_[0] << ':' << roundWins_[1]
                       << " draws=" << drawnRounds_ << '\n';
            }
        }
        MoveFileExW(matchTemp.c_str(), (profileDirectory_ / L"last_match.log").c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    }

    void tick()
    {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - lastFrame_).count();
        lastFrame_ = now;
        const float visualStep = static_cast<float>(std::clamp(elapsed, 0.0, 0.05));
        visualClock_ += visualStep;
        hitFlash_ = std::max(0.0F, hitFlash_ - visualStep * 2.5F);
        cameraShake_ = std::max(0.0F, cameraShake_ - visualStep * 48.0F);

        for (auto& particle : particles_) {
            particle.x += particle.vx * visualStep;
            particle.y += particle.vy * visualStep;
            particle.vy += 190.0F * visualStep;
            particle.life -= visualStep;
        }
        particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
            [](const Particle& particle) { return particle.life <= 0.0F; }), particles_.end());

        if (screen_ == Screen::Fight && !paused_ && combat_.active()) {
            combat_.advance(elapsed);
            simulationTicks_ += static_cast<std::uint64_t>(std::max(0.0, elapsed) *
                static_cast<double>(kCombatTicksPerSecond));
            collectCombatEvents();
            if (combat_.finished() && !roundSettled_) settleRound();
        }
    }

    void collectCombatEvents()
    {
        for (const auto& event : combat_.events()) {
            if (event.sequence <= lastEventSequence_) continue;
            lastEventSequence_ = event.sequence;
            eventLog_.push_back(event.message);
            if (eventLog_.size() > 5) eventLog_.erase(eventLog_.begin());
            if (event.type == CombatEventType::HitConnected ||
                event.type == CombatEventType::CounterConnected ||
                event.type == CombatEventType::GuardBreak) {
                cameraShake_ = std::max(cameraShake_, event.damage >= 140 ? 18.0F : 10.0F);
                hitFlash_ = std::max(hitFlash_, event.type == CombatEventType::GuardBreak ? 0.9F : 0.55F);
                const auto& state = event.actor == 0 ? combat_.player_two() : combat_.player_one();
                spawnImpact(static_cast<float>(state.x), 475.0F,
                    event.type == CombatEventType::GuardBreak ? 22 : 14,
                    event.type == CombatEventType::GuardBreak ? Color{255,230,0} : Color{255,255,255});
            } else if (event.type == CombatEventType::AttackBlocked) {
                const auto& state = event.actor == 0 ? combat_.player_one() : combat_.player_two();
                spawnImpact(static_cast<float>(state.x), 480.0F, 7, {190,205,220});
            }
        }
    }

    void spawnImpact(float x, float y, int count, Color color)
    {
        std::uint32_t state = static_cast<std::uint32_t>(matchSeed_ ^ simulationTicks_ ^
            static_cast<std::uint64_t>(particles_.size() + count));
        for (int index = 0; index < count; ++index) {
            state = state * 1664525u + 1013904223u;
            const float angle = static_cast<float>(state % 6283u) / 1000.0F;
            state = state * 1664525u + 1013904223u;
            const float speed = 70.0F + static_cast<float>(state % 230u);
            particles_.push_back({x, y, std::cos(angle) * speed, std::sin(angle) * speed - 55.0F,
                0.28F + static_cast<float>(state % 40u) / 100.0F,
                2.0F + static_cast<float>(state % 5u), color});
        }
        if (particles_.size() > 180) particles_.erase(particles_.begin(), particles_.begin() + 60);
    }

    void newMatch()
    {
        std::random_device source;
        matchSeed_ = (static_cast<std::uint64_t>(source()) << 32) ^ source();
        round_ = 1;
        roundWins_[0] = 0;
        roundWins_[1] = 0;
        drawnRounds_ = 0;
        profileSaved_ = false;
        beginPlanning();
    }

    void beginPlanning()
    {
        for (int player = 0; player < 2; ++player) {
            plans_[player].fill(CombatAction::Guard);
            planFilled_[player].fill(false);
        }
        activePlanner_ = 0;
        selectedCell_ = 0;
        paused_ = false;
        roundSettled_ = false;
        if (mode_ == MatchMode::Arcade) planFilled_[1].fill(true);
        screen_ = Screen::Plan;
    }

    [[nodiscard]] int planCount(int player) const noexcept
    {
        return static_cast<int>(std::count(planFilled_[player].begin(),
            planFilled_[player].end(), true));
    }

    [[nodiscard]] bool plansReady() const noexcept
    {
        return planCount(0) == 8 && (mode_ == MatchMode::Arcade || planCount(1) == 8);
    }

    void assignAction(CombatAction action)
    {
        if (screen_ != Screen::Plan || activePlanner_ > 1) return;
        plans_[activePlanner_][static_cast<std::size_t>(selectedCell_)] = action;
        planFilled_[activePlanner_][static_cast<std::size_t>(selectedCell_)] = true;
    }

    void clearSelectedAction()
    {
        plans_[activePlanner_][static_cast<std::size_t>(selectedCell_)] = CombatAction::Guard;
        planFilled_[activePlanner_][static_cast<std::size_t>(selectedCell_)] = false;
    }

    void buildCpuPlan()
    {
        std::array<int, 3> counts{};
        for (const auto action : plans_[0]) ++counts[static_cast<std::size_t>(action)];
        const auto dominant = static_cast<CombatAction>(
            std::distance(counts.begin(), std::max_element(counts.begin(), counts.end())));
        std::mt19937 generator(static_cast<std::uint32_t>(matchSeed_ ^
            (static_cast<std::uint64_t>(round_) * 0x9e3779b9u) ^
            (static_cast<std::uint64_t>(fighters_[1] + 1) * 0x85ebca6bu)));
        std::uniform_int_distribution<int> choice(0, 99);
        std::uniform_int_distribution<int> randomAction(0, 2);
        for (std::size_t slot = 0; slot < kCombatCellCount; ++slot) {
            const int roll = choice(generator);
            if (roll < 48) plans_[1][slot] = counterTo(plans_[0][slot]);
            else if (roll < 76) plans_[1][slot] = counterTo(dominant);
            else plans_[1][slot] = static_cast<CombatAction>(randomAction(generator));
            if (slot >= 2 && plans_[0][slot - 2] == CombatAction::Hand &&
                plans_[0][slot - 1] == CombatAction::Hand &&
                plans_[0][slot] == CombatAction::Foot && roll < 62)
                plans_[1][slot - 1] = CombatAction::Guard;
        }
        planFilled_[1].fill(true);
    }

    void startRound()
    {
        if (!plansReady()) return;
        if (mode_ == MatchMode::Arcade) buildCpuPlan();

        ProceduralCombatConfig config{};
        const auto& first = kFighters[static_cast<std::size_t>(fighters_[0])];
        const auto& second = kFighters[static_cast<std::size_t>(fighters_[1])];
        config.player_one = {first.name, first.health, first.hand, first.foot, first.speed, first.guard};
        config.player_two = {second.name, second.health, second.hand, second.foot, second.speed, second.guard};
        config.arena_width = kWidth;
        config.player_one_start_x = 360;
        config.player_two_start_x = 920;
        config.min_cell_seconds = 5;
        config.max_cell_seconds = 15;
        config.seed = static_cast<std::uint32_t>(matchSeed_ ^
            (static_cast<std::uint64_t>(fighters_[0] + 1) * 0x9e3779b9u) ^
            (static_cast<std::uint64_t>(fighters_[1] + 1) * 0x85ebca6bu) ^
            static_cast<std::uint64_t>(round_));
        combat_.start(config, plans_[0], plans_[1]);
        simulationTicks_ = 0;
        lastEventSequence_ = 0;
        paused_ = false;
        roundSettled_ = false;
        particles_.clear();
        eventLog_.clear();
        screen_ = Screen::Fight;
        collectCombatEvents();
    }

    void settleRound()
    {
        if (roundSettled_) return;
        roundSettled_ = true;
        if (combat_.draw()) ++drawnRounds_;
        else if (combat_.winner() == 0) ++roundWins_[0];
        else if (combat_.winner() == 1) ++roundWins_[1];

        if (roundWins_[0] >= 2 || roundWins_[1] >= 2 || round_ >= 3) {
            screen_ = Screen::Result;
            saveProfileAndMatch();
        } else {
            screen_ = Screen::RoundBreak;
        }
    }

    void startNextRound()
    {
        ++round_;
        beginPlanning();
    }

    void render(Graphics& graphics)
    {
        switch (screen_) {
        case Screen::Title: renderTitle(graphics); break;
        case Screen::Select: renderSelection(graphics); break;
        case Screen::Plan: renderPlanning(graphics); break;
        case Screen::Fight: renderFight(graphics); break;
        case Screen::RoundBreak: renderRoundBreak(graphics); break;
        case Screen::Result: renderResult(graphics); break;
        }
    }

    void rounded(Graphics& graphics, const Rect& rect, float radius, Color fill,
        Color outline = {62,79,98}, float outlineWidth = 1.0F)
    {
        GraphicsPath path;
        const float diameter = radius * 2.0F;
        path.AddArc(rect.x, rect.y, diameter, diameter, 180.0F, 90.0F);
        path.AddArc(rect.x + rect.w - diameter, rect.y, diameter, diameter, 270.0F, 90.0F);
        path.AddArc(rect.x + rect.w - diameter, rect.y + rect.h - diameter, diameter, diameter, 0.0F, 90.0F);
        path.AddArc(rect.x, rect.y + rect.h - diameter, diameter, diameter, 90.0F, 90.0F);
        path.CloseFigure();
        SolidBrush brush(gdip(fill));
        graphics.FillPath(&brush, &path);
        if (outlineWidth > 0.0F) {
            Pen pen(gdip(outline), outlineWidth);
            graphics.DrawPath(&pen, &path);
        }
    }

    void text(Graphics& graphics, std::string_view value, const Rect& rect,
        Color color = ui::textPrimary, float size = 16.0F, bool bold = false,
        StringAlignment alignment = StringAlignmentNear)
    {
        const std::wstring wide = widen(value);
        textWide(graphics, wide, rect, color, size, bold, alignment);
    }

    void textWide(Graphics& graphics, const std::wstring& value, const Rect& rect,
        Color color, float size, bool bold, StringAlignment alignment)
    {
        FontFamily family(L"Segoe UI");
        Font font(&family, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush brush(gdip(color));
        StringFormat format;
        format.SetAlignment(alignment);
        format.SetLineAlignment(StringAlignmentCenter);
        format.SetTrimming(StringTrimmingEllipsisCharacter);
        format.SetFormatFlags(StringFormatFlagsNoWrap);
        const RectF bounds(rect.x, rect.y, rect.w, rect.h);
        graphics.DrawString(value.c_str(), static_cast<INT>(value.size()),
            &font, bounds, &format, &brush);
    }

    void button(Graphics& graphics, const Rect& rect, std::string_view label,
        bool active = false, bool enabled = true, float size = 16.0F)
    {
        const Color surface = enabled ? (active ? Color{55,60,45} : ui::panelSurfaceRaised)
                                      : Color{20,25,32};
        rounded(graphics, rect, 9.0F, surface,
            active ? ui::signalYellow : ui::panelOutline, active ? 2.0F : 1.0F);
        Pen bevel(gdip({255,255,255}, enabled ? (active ? 76 : 34) : 16), 1.0F);
        graphics.DrawLine(&bevel, rect.x + 8.0F, rect.y + 2.0F,
            rect.x + rect.w - 8.0F, rect.y + 2.0F);
        Pen lowerEdge(gdip({0,0,0}, 110), 1.0F);
        graphics.DrawLine(&lowerEdge, rect.x + 8.0F, rect.y + rect.h - 2.0F,
            rect.x + rect.w - 8.0F, rect.y + rect.h - 2.0F);
        if (active) {
            Pen edge(gdip(ui::signalYellow), 2.0F);
            graphics.DrawLine(&edge, rect.x + 18.0F, rect.y + 3.0F,
                rect.x + rect.w - 18.0F, rect.y + 3.0F);
        }
        text(graphics, label, {rect.x + 8.0F, rect.y + 2.0F, rect.w - 16.0F, rect.h - 4.0F},
            enabled ? ui::textPrimary : ui::textMuted, size, true, StringAlignmentCenter);
    }

    void panel(Graphics& graphics, const Rect& rect)
    {
        rounded(graphics, {rect.x + 3.0F, rect.y + 4.0F, rect.w, rect.h},
            12.0F, ui::panelShadow, ui::panelShadow, 0.0F);
        rounded(graphics, rect, 12.0F, ui::panelSurface, ui::panelOutline, 1.0F);
        Pen glassEdge(gdip({255,255,255}, 38), 1.0F);
        graphics.DrawLine(&glassEdge, rect.x + 8.0F, rect.y + 5.0F,
            rect.x + rect.w - 8.0F, rect.y + 5.0F);
        Pen insetEdge(gdip({0,0,0}, 76), 1.0F);
        graphics.DrawLine(&insetEdge, rect.x + 8.0F, rect.y + rect.h - 4.0F,
            rect.x + rect.w - 8.0F, rect.y + rect.h - 4.0F);
        Pen accent(gdip(ui::signalYellow), 2.0F);
        graphics.DrawLine(&accent, rect.x + 18.0F, rect.y + 2.0F,
            rect.x + rect.w - 18.0F, rect.y + 2.0F);
    }

    void backdrop(Graphics& graphics, int arenaIndex)
    {
        const auto& arena = kArenas[static_cast<std::size_t>(std::clamp(arenaIndex, 0, 8))];
        LinearGradientBrush sky(
            RectF(0.0F, 0.0F, static_cast<float>(kWidth), static_cast<float>(kHeight)),
            gdip({5,8,13}), gdip(arena.sky), LinearGradientModeVertical);
        graphics.FillRectangle(&sky, 0, 0, kWidth, kHeight);

        const float pulse = 0.5F + 0.5F * std::sin(visualClock_ * 0.75F);
        SolidBrush halo(gdip(arena.glow, static_cast<BYTE>(20.0F + pulse * 22.0F)));
        graphics.FillEllipse(&halo, 455.0F, 110.0F, 370.0F, 370.0F);

        const Color buildingColor{10,14,22};
        for (int index = 0; index < 15; ++index) {
            const float width = 48.0F + static_cast<float>((index * 29) % 38);
            const float height = 70.0F + static_cast<float>((index * 47) % 150);
            const float x = static_cast<float>(index) * 92.0F - 20.0F;
            const float y = 455.0F - height;
            SolidBrush building(gdip(buildingColor));
            graphics.FillRectangle(&building, x, y, width, height);
            Pen window(gdip(arena.glow, 85), 2.0F);
            for (int row = 0; row < 4; ++row) {
                if (((index + row) % 3) == 0)
                    graphics.DrawLine(&window, x + 11.0F, y + 18.0F + row * 19.0F,
                        x + width - 10.0F, y + 18.0F + row * 19.0F);
            }
        }

        SolidBrush floor(gdip(arena.floor));
        graphics.FillRectangle(&floor, 0, 465, kWidth, 255);
        Pen horizon(gdip(arena.glow, 155), 2.0F);
        graphics.DrawLine(&horizon, 0.0F, 466.0F, static_cast<float>(kWidth), 466.0F);
        Pen grid(gdip({100,125,150}, 65), 1.0F);
        for (int index = 0; index <= 16; ++index) {
            const float x = static_cast<float>(index) * 80.0F;
            graphics.DrawLine(&grid, 640.0F, 466.0F, x, 720.0F);
        }
        for (int row = 0; row < 5; ++row) {
            const float y = 486.0F + static_cast<float>(row * row * 9);
            graphics.DrawLine(&grid, 0.0F, y, static_cast<float>(kWidth), y);
        }

        Pen scan(gdip({255,255,255}, 9), 1.0F);
        for (int row = 0; row < 12; ++row) {
            const float y = std::fmod(visualClock_ * 34.0F + row * 67.0F,
                static_cast<float>(kHeight));
            graphics.DrawLine(&scan, 0.0F, y, static_cast<float>(kWidth), y);
        }
    }

    void drawPortrait(Graphics& graphics, int fighterIndex, const Rect& destination)
    {
        const auto index = static_cast<std::size_t>(std::clamp(fighterIndex, 0, 28));
        Bitmap* atlas = index < 14 ? portraitAtlas_ : combatAtlas_;
        if (atlas && atlas->GetLastStatus() == Ok) {
            const int slot = index < 14 ? static_cast<int>(index) : static_cast<int>(index - 14);
            const int columns = index < 14 ? 4 : 5;
            const int cell = index < 14 ? 64 : 128;
            const int sx = (slot % columns) * cell;
            const int sy = (slot / columns) * cell;
            graphics.DrawImage(atlas,
                RectF(destination.x, destination.y, destination.w, destination.h),
                static_cast<REAL>(sx), static_cast<REAL>(sy),
                static_cast<REAL>(cell), static_cast<REAL>(cell), UnitPixel);
            return;
        }

        const auto& fighter = kFighters[index];
        rounded(graphics, destination, 8.0F, fighter.ink, fighter.accent, 2.0F);
        text(graphics, std::string_view(fighter.name).substr(0, 2),
            destination, fighter.accent, std::min(destination.h * 0.45F, 30.0F),
            true, StringAlignmentCenter);
    }

    void drawFighter(Graphics& graphics, int index, const FighterCombatState& state,
        float groundY, int player, bool preview = false)
    {
        const auto fighterIndex = static_cast<std::size_t>(std::clamp(index, 0, 28));
        const auto& fighter = kFighters[fighterIndex];
        const float centerX = static_cast<float>(state.x);
        const float jump = preview ? 0.0F : static_cast<float>(state.jump_height);
        const float hipY = groundY - 45.0F - jump;
        const float size = preview ? 1.03F : 1.08F;

        const MotionClip clip = preview ? MotionClip::Idle :
            motionClipForCombat(state.motion, state.attack_action, state.attack_side);
        const std::size_t frames = std::max<std::size_t>(1, motionFrameCount(clip));
        const std::size_t frame = static_cast<std::size_t>(
            (simulationTicks_ / 5u + static_cast<std::uint64_t>(player * 13)) % frames);
        const FighterMotionPose pose = sampleFighterMotion(fighterIndex, clip, frame,
            preview ? (player == 0 ? 1 : -1) : state.facing);

        const float bodyX = centerX + pose.body_lean * 0.18F;
        const auto point = [&](MotionPoint source) {
            return PointF(centerX + (source.x + pose.body_lean * 0.18F) * size,
                hipY + source.y * size);
        };
        const PointF hip(bodyX, hipY);
        const PointF shoulderLeft(bodyX - 18.0F * size, hipY - 62.0F * size);
        const PointF shoulderRight(bodyX + 18.0F * size, hipY - 62.0F * size);
        const PointF head(bodyX + pose.head_tilt * size, hipY - 91.0F * size);

        SolidBrush shadow(gdip({0,0,0}, 95));
        graphics.FillEllipse(&shadow, centerX - 54.0F, groundY - 8.0F, 108.0F, 17.0F);
        SolidBrush aura(gdip(fighter.accent, static_cast<BYTE>(preview ? 25 : 24)));
        graphics.FillEllipse(&aura, centerX - 72.0F, hipY - 120.0F, 144.0F, 230.0F);

        const auto bone = [&](PointF first, PointF second, float width) {
            Pen outline(gdip({7,10,16}), width + 6.0F);
            outline.SetStartCap(LineCapRound);
            outline.SetEndCap(LineCapRound);
            graphics.DrawLine(&outline, first, second);
            Pen core(gdip(fighter.ink), width);
            core.SetStartCap(LineCapRound);
            core.SetEndCap(LineCapRound);
            graphics.DrawLine(&core, first, second);
            Pen highlight(gdip(fighter.accent, 190), std::max(2.0F, width * 0.23F));
            highlight.SetStartCap(LineCapRound);
            highlight.SetEndCap(LineCapRound);
            graphics.DrawLine(&highlight, first, second);
        };

        bone(shoulderLeft, shoulderRight, 20.0F * size);
        bone(PointF(bodyX, hipY - 57.0F * size), hip, 28.0F * size);
        bone(shoulderLeft, point(pose.left_elbow), 12.0F * size);
        bone(point(pose.left_elbow), point(pose.left_hand), 10.0F * size);
        bone(shoulderRight, point(pose.right_elbow), 12.0F * size);
        bone(point(pose.right_elbow), point(pose.right_hand), 10.0F * size);
        bone(hip, point(pose.left_knee), 15.0F * size);
        bone(point(pose.left_knee), point(pose.left_foot), 12.0F * size);
        bone(hip, point(pose.right_knee), 15.0F * size);
        bone(point(pose.right_knee), point(pose.right_foot), 12.0F * size);

        SolidBrush body(gdip(fighter.ink));
        graphics.FillEllipse(&body, bodyX - 25.0F * size, hipY - 65.0F * size,
            50.0F * size, 70.0F * size);
        Pen bodyEdge(gdip(fighter.accent), 2.5F);
        graphics.DrawEllipse(&bodyEdge, bodyX - 25.0F * size, hipY - 65.0F * size,
            50.0F * size, 70.0F * size);
        SolidBrush headBrush(gdip(fighter.ink));
        graphics.FillEllipse(&headBrush, head.X - 19.0F * size,
            head.Y - 20.0F * size, 38.0F * size, 38.0F * size);
        Pen headEdge(gdip(fighter.accent), 3.0F);
        graphics.DrawEllipse(&headEdge, head.X - 19.0F * size,
            head.Y - 20.0F * size, 38.0F * size, 38.0F * size);
        SolidBrush joint(gdip(fighter.accent));
        for (const auto jointPoint : {point(pose.left_hand), point(pose.right_hand),
            point(pose.left_foot), point(pose.right_foot)}) {
            graphics.FillEllipse(&joint, jointPoint.X - 5.0F, jointPoint.Y - 5.0F, 10.0F, 10.0F);
        }

        if (!preview && state.guarding) {
            Pen guard(gdip(ui::signalYellow, 195), 4.0F);
            graphics.DrawArc(&guard, centerX - 60.0F, hipY - 110.0F,
                120.0F, 165.0F, 205.0F, 130.0F);
        }
        if (!preview && state.motion == CombatMotion::Knockout) {
            text(graphics, "K.O.", {centerX - 55.0F, hipY - 150.0F, 110.0F, 32.0F},
                ui::signalYellow, 27.0F, true, StringAlignmentCenter);
        }
        text(graphics, fighter.name, {centerX - 90.0F, groundY + 3.0F, 180.0F, 24.0F},
            ui::textPrimary, 13.0F, true, StringAlignmentCenter);
    }

    void renderTitle(Graphics& graphics)
    {
        backdrop(graphics, 0);
        FighterCombatState previewOne{};
        previewOne.x = 350;
        previewOne.facing = 1;
        drawFighter(graphics, 0, previewOne, 560.0F, 0, true);
        FighterCombatState opponent{};
        opponent.x = 930;
        opponent.facing = -1;
        drawFighter(graphics, 1, opponent, 560.0F, 1, true);

        panel(graphics, {64, 62, 620, 490});
        textWide(graphics, L"POTREBY", {96, 112, 560, 116},
            ui::textPrimary, 88.0F, true, StringAlignmentNear);
        text(graphics, "TACTICAL 2D ARCADE FIGHTER",
            {102, 226, 540, 30}, ui::signalYellow, 19.0F, true);
        text(graphics, "PLAN EIGHT. WATCH EVERYTHING.",
            {102, 276, 540, 36}, ui::textPrimary, 24.0F, true);
        text(graphics, "Every round begins with eight committed choices.",
            {102, 328, 520, 26}, ui::textSecondary, 16.0F);
        text(graphics, "Hand / Foot / Guard. Then the arena decides.",
            {102, 356, 520, 26}, ui::textSecondary, 16.0F);
        text(graphics, "29 FIGHTERS     9 ARENAS     BEST OF 3",
            {102, 430, 530, 30}, ui::signalYellow, 16.0F, true);
        text(graphics, "LOCAL SAVES  " + std::to_string(profileWins_) + " W  /  " +
            std::to_string(profileLosses_) + " L",
            {102, 476, 510, 24}, ui::textMuted, 13.0F, true);

        panel(graphics, {734, 118, 488, 432});
        text(graphics, "CHOOSE YOUR MATCH", {772, 150, 412, 32},
            ui::textSecondary, 14.0F, true);
        button(graphics, {772, 220, 412, 82}, "ARCADE  /  ADAPTIVE CPU", true, true, 21.0F);
        button(graphics, {772, 326, 412, 82}, "LOCAL VERSUS  /  TWO PLAYERS", false, true, 19.0F);
        button(graphics, {772, 432, 412, 58}, "QUIT", false, true, 15.0F);
        text(graphics, "MOUSE OR KEYBOARD     ENTER: ARCADE     2: VERSUS",
            {732, 620, 490, 26}, ui::textMuted, 12.0F, true, StringAlignmentCenter);
    }

    void renderSelection(Graphics& graphics)
    {
        backdrop(graphics, arena_);
        panel(graphics, {32, 24, 1216, 672});
        text(graphics, "SELECT YOUR FIGHTERS", {58, 42, 560, 42},
            ui::textPrimary, 30.0F, true);
        text(graphics, mode_ == MatchMode::Arcade ? "ARCADE / CPU OPPONENT" :
            "LOCAL VERSUS / TWO HUMAN PLANS",
            {650, 48, 550, 28}, ui::signalYellow, 14.0F, true, StringAlignmentFar);

        button(graphics, {62, 104, 240, 48}, "PLAYER 1  /  " + std::string(kFighters[fighters_[0]].name),
            activePlanner_ == 0, true, 14.0F);
        button(graphics, {314, 104, 240, 48},
            mode_ == MatchMode::Arcade ? "CPU  /  ADAPTIVE" :
                "PLAYER 2  /  " + std::string(kFighters[fighters_[1]].name),
            activePlanner_ == 1 && mode_ == MatchMode::Versus, mode_ == MatchMode::Versus, 14.0F);

        constexpr float left = 62.0F;
        constexpr float top = 170.0F;
        constexpr float tileWidth = 183.0F;
        constexpr float tileHeight = 72.0F;
        constexpr float gapX = 12.0F;
        constexpr float gapY = 8.0F;
        for (std::size_t index = 0; index < kFighters.size(); ++index) {
            const int column = static_cast<int>(index % 6);
            const int row = static_cast<int>(index / 6);
            const Rect tile{left + column * (tileWidth + gapX),
                top + row * (tileHeight + gapY), tileWidth, tileHeight};
            const bool selected = fighters_[activePlanner_] == static_cast<int>(index) &&
                (activePlanner_ == 0 || mode_ == MatchMode::Versus);
            rounded(graphics, tile, 8.0F,
                selected ? Color{52,52,36} : ui::panelSurfaceRaised,
                selected ? ui::signalYellow : ui::panelOutline, selected ? 2.0F : 1.0F);
            drawPortrait(graphics, static_cast<int>(index), {tile.x + 8.0F, tile.y + 8.0F, 56.0F, 56.0F});
            text(graphics, kFighters[index].name,
                {tile.x + 74.0F, tile.y + 9.0F, 100.0F, 22.0F},
                ui::textPrimary, 14.0F, true);
            text(graphics, kFighters[index].archetype,
                {tile.x + 74.0F, tile.y + 33.0F, 104.0F, 27.0F},
                ui::textMuted, 9.0F, true);
        }

        text(graphics, "ARENA", {64, 582, 78, 30}, ui::signalYellow, 13.0F, true);
        button(graphics, {148, 573, 42, 42}, "<", false, true, 18.0F);
        text(graphics, kArenas[static_cast<std::size_t>(arena_)].name,
            {200, 574, 270, 40}, ui::textPrimary, 17.0F, true);
        text(graphics, kArenas[static_cast<std::size_t>(arena_)].mood,
            {474, 578, 260, 32}, ui::textMuted, 11.0F, true);
        button(graphics, {744, 573, 42, 42}, ">", false, true, 18.0F);
        button(graphics, {936, 573, 250, 52}, "CONTINUE  /  PLAN ROUND 1", true, true, 14.0F);
        button(graphics, {62, 636, 150, 40}, "BACK", false, true, 13.0F);
        text(graphics, "29 ACTIVE SLOTS  /  SLOT 30 RESERVED",
            {232, 640, 490, 28}, ui::textMuted, 11.0F, true);
    }

    void drawPlanSlot(Graphics& graphics, int player, int slot, const Rect& rect, bool active)
    {
        const bool filled = planFilled_[player][static_cast<std::size_t>(slot)];
        const auto action = plans_[player][static_cast<std::size_t>(slot)];
        Color accent = filled ? ui::signalYellow : ui::panelOutline;
        rounded(graphics, rect, 10.0F,
            active ? Color{54,52,34} : ui::panelSurfaceRaised,
            active ? ui::signalYellow : accent, active ? 2.5F : 1.0F);
        text(graphics, "CELL " + std::to_string(slot + 1),
            {rect.x + 8.0F, rect.y + 8.0F, rect.w - 16.0F, 22.0F},
            ui::textMuted, 10.0F, true);
        if (!filled) {
            text(graphics, "EMPTY", {rect.x + 8.0F, rect.y + 36.0F, rect.w - 16.0F, 38.0F},
                ui::textMuted, 17.0F, true, StringAlignmentCenter);
        } else {
            const char* label = action == CombatAction::Hand ? "HAND" :
                action == CombatAction::Foot ? "FOOT" : "GUARD";
            const char* detail = action == CombatAction::Hand ? "PUNCH" :
                action == CombatAction::Foot ? "KICK" : "DEFEND";
            text(graphics, label, {rect.x + 8.0F, rect.y + 33.0F, rect.w - 16.0F, 27.0F},
                ui::signalYellow, 17.0F, true, StringAlignmentCenter);
            text(graphics, detail, {rect.x + 8.0F, rect.y + 61.0F, rect.w - 16.0F, 18.0F},
                ui::textMuted, 9.0F, true, StringAlignmentCenter);
        }
    }

    void renderPlanning(Graphics& graphics)
    {
        backdrop(graphics, arena_);
        panel(graphics, {32, 24, 1216, 672});
        text(graphics, "ROUND " + std::to_string(round_) + "  /  BEST OF 3",
            {60, 44, 500, 40}, ui::textPrimary, 29.0F, true);
        text(graphics, "COMMIT EIGHT ACTION CELLS",
            {690, 49, 510, 28}, ui::signalYellow, 15.0F, true, StringAlignmentFar);
        button(graphics, {62, 104, 252, 52}, "PLAYER 1 PLAN  /  " +
            std::to_string(planCount(0)) + " OF 8", activePlanner_ == 0, true, 14.0F);
        button(graphics, {328, 104, 252, 52},
            mode_ == MatchMode::Arcade ? "CPU PLAN  /  GENERATED" :
                "PLAYER 2 PLAN  /  " + std::to_string(planCount(1)) + " OF 8",
            activePlanner_ == 1 && mode_ == MatchMode::Versus,
            mode_ == MatchMode::Versus, 14.0F);

        constexpr float x = 50.0F;
        constexpr float width = 140.0F;
        constexpr float gap = 8.0F;
        for (int slot = 0; slot < 8; ++slot) {
            drawPlanSlot(graphics, activePlanner_, slot,
                {x + slot * (width + gap), 210.0F, width, 112.0F},
                selectedCell_ == slot);
        }

        panel(graphics, {60, 362, 1160, 112});
        text(graphics, "SELECT THE ACTION FOR CELL " + std::to_string(selectedCell_ + 1),
            {86, 374, 560, 26}, ui::textSecondary, 13.0F, true);
        button(graphics, {86, 414, 210, 48}, "1  /  HAND", false,
            mode_ == MatchMode::Versus ? true : activePlanner_ == 0, 15.0F);
        button(graphics, {316, 414, 210, 48}, "2  /  FOOT", false,
            mode_ == MatchMode::Versus ? true : activePlanner_ == 0, 15.0F);
        button(graphics, {546, 414, 210, 48}, "3  /  GUARD", false,
            mode_ == MatchMode::Versus ? true : activePlanner_ == 0, 15.0F);
        button(graphics, {786, 414, 154, 48}, "CLEAR CELL", false, true, 13.0F);

        const int readyOne = planCount(0);
        const int readyTwo = mode_ == MatchMode::Arcade ? 8 : planCount(1);
        const bool ready = plansReady();
        text(graphics, "P1  " + std::to_string(readyOne) + "/8 LOCKED",
            {86, 510, 280, 24}, ui::textSecondary, 13.0F, true);
        text(graphics, mode_ == MatchMode::Arcade ? "CPU  ADAPTIVE PLAN" :
            "P2  " + std::to_string(readyTwo) + "/8 LOCKED",
            {380, 510, 310, 24}, ui::textSecondary, 13.0F, true);
        text(graphics, "A round resolves automatically at 60 ticks per second.",
            {86, 544, 660, 25}, ui::textMuted, 12.0F);
        text(graphics, "No manual movement or attack inputs during combat.",
            {86, 570, 660, 25}, ui::textMuted, 12.0F);
        button(graphics, {866, 536, 320, 68}, "LOCK PLANS  /  START ROUND",
            ready, ready, 17.0F);
        button(graphics, {62, 626, 150, 40}, "BACK", false, true, 13.0F);
        text(graphics, "TAB: SWITCH PLAYER     1 / 2 / 3: ASSIGN     LEFT / RIGHT: CELL",
            {232, 632, 650, 28}, ui::textMuted, 10.0F, true);
    }

    void drawHealthBar(Graphics& graphics, float x, float y, float width,
        int health, int maximum, bool rightAligned)
    {
        const float ratio = maximum > 0 ? std::clamp(
            static_cast<float>(health) / static_cast<float>(maximum), 0.0F, 1.0F) : 0.0F;
        rounded(graphics, {x, y, width, 18.0F}, 6.0F, {8,12,18}, ui::panelOutline, 1.0F);
        SolidBrush fill(gdip(ui::signalYellow));
        const float fillWidth = width * ratio;
        if (fillWidth > 0.0F) {
            graphics.FillRectangle(&fill, rightAligned ? x + width - fillWidth : x,
                y + 2.0F, fillWidth, 14.0F);
        }
    }

    void drawGuardBar(Graphics& graphics, float x, float y, float width,
        const FighterCombatState& state, bool rightAligned)
    {
        const float ratio = state.guard_pressure_limit > 0 ?
            std::clamp(static_cast<float>(state.guard_pressure) /
                static_cast<float>(state.guard_pressure_limit), 0.0F, 1.0F) : 0.0F;
        rounded(graphics, {x, y, width, 8.0F}, 3.0F, {8,12,18}, ui::panelOutline, 1.0F);
        SolidBrush fill(gdip({255,146,91}));
        const float fillWidth = width * ratio;
        if (fillWidth > 0.0F) graphics.FillRectangle(&fill,
            rightAligned ? x + width - fillWidth : x, y + 1.0F, fillWidth, 6.0F);
    }

    void drawCombatPlan(Graphics& graphics, int player, float x, float y, float width)
    {
        const float gap = 5.0F;
        const float cellWidth = (width - gap * 7.0F) / 8.0F;
        const auto& plan = plans_[player];
        const int activeCell = std::clamp(combat_.current_cell(), 0, 7);
        for (int slot = 0; slot < 8; ++slot) {
            const bool active = slot == activeCell;
            const Color fill = active ? Color{63,57,31} : ui::panelSurfaceRaised;
            rounded(graphics, {x + slot * (cellWidth + gap), y, cellWidth, 31.0F},
                5.0F, fill, active ? ui::signalYellow : ui::panelOutline, active ? 2.0F : 1.0F);
            const char* mark = plan[static_cast<std::size_t>(slot)] == CombatAction::Hand ? "H" :
                plan[static_cast<std::size_t>(slot)] == CombatAction::Foot ? "F" : "G";
            text(graphics, std::to_string(slot + 1) + " " + mark,
                {x + slot * (cellWidth + gap) + 2.0F, y + 1.0F, cellWidth - 4.0F, 28.0F},
                active ? ui::signalYellow : ui::textSecondary, 11.0F, true,
                StringAlignmentCenter);
        }
    }

    void renderFight(Graphics& graphics)
    {
        backdrop(graphics, arena_);
        const auto& one = combat_.player_one();
        const auto& two = combat_.player_two();
        const auto& first = kFighters[static_cast<std::size_t>(fighters_[0])];
        const auto& second = kFighters[static_cast<std::size_t>(fighters_[1])];

        panel(graphics, {26, 18, 1228, 152});
        text(graphics, first.name, {56, 32, 310, 34}, ui::textPrimary, 24.0F, true);
        text(graphics, mode_ == MatchMode::Arcade ? "PLAYER 1" : "PLAYER 1 / LOCAL",
            {58, 65, 250, 20}, ui::textMuted, 11.0F, true);
        drawHealthBar(graphics, 58.0F, 91.0F, 480.0F, one.health, first.health, false);
        drawGuardBar(graphics, 58.0F, 117.0F, 480.0F, one, false);

        text(graphics, second.name, {914, 32, 310, 34}, ui::textPrimary, 24.0F, true,
            StringAlignmentFar);
        text(graphics, mode_ == MatchMode::Arcade ? "ADAPTIVE CPU" : "PLAYER 2 / LOCAL",
            {974, 65, 250, 20}, ui::textMuted, 11.0F, true, StringAlignmentFar);
        drawHealthBar(graphics, 742.0F, 91.0F, 480.0F, two.health, second.health, true);
        drawGuardBar(graphics, 742.0F, 117.0F, 480.0F, two, true);

        text(graphics, "ROUND " + std::to_string(round_) + " / 3",
            {546, 30, 188, 30}, ui::signalYellow, 19.0F, true, StringAlignmentCenter);
        text(graphics, std::to_string(roundWins_[0]) + "  :  " +
            std::to_string(roundWins_[1]),
            {546, 61, 188, 33}, ui::textPrimary, 21.0F, true, StringAlignmentCenter);
        text(graphics, "CELL " + std::to_string(std::clamp(combat_.current_cell() + 1, 1, 8)) +
            " / 8", {546, 100, 188, 22}, ui::textSecondary, 12.0F, true, StringAlignmentCenter);

        drawCombatPlan(graphics, 0, 58.0F, 143.0F, 480.0F);
        drawCombatPlan(graphics, 1, 742.0F, 143.0F, 480.0F);

        const float shakeX = cameraShake_ > 0.0F ?
            std::sin(visualClock_ * 57.0F) * cameraShake_ * 0.25F : 0.0F;
        drawFighter(graphics, fighters_[0], one, 526.0F, 0);
        drawFighter(graphics, fighters_[1], two, 526.0F, 1);
        if (shakeX != 0.0F) {
            Pen motion(gdip(ui::signalYellow, 90), 2.0F);
            graphics.DrawLine(&motion, 0.0F, 526.0F + shakeX,
                static_cast<float>(kWidth), 526.0F - shakeX);
        }

        for (const auto& particle : particles_) {
            const BYTE alpha = static_cast<BYTE>(std::clamp(particle.life * 450.0F, 0.0F, 255.0F));
            SolidBrush brush(gdip(particle.color, alpha));
            graphics.FillEllipse(&brush, particle.x - particle.size,
                particle.y - particle.size, particle.size * 2.0F, particle.size * 2.0F);
        }

        const int duration = std::max(1, combat_.current_cell_duration_ticks());
        const float progress = std::clamp(
            static_cast<float>(combat_.current_cell_elapsed_ticks()) /
            static_cast<float>(duration), 0.0F, 1.0F);
        panel(graphics, {26, 576, 1228, 118});
        text(graphics, "PROCEDURAL RESOLUTION",
            {50, 584, 320, 25}, ui::signalYellow, 12.0F, true);
        text(graphics, "PHASE " + std::to_string(std::max(0, combat_.current_procedure() + 1)) +
            " / 15", {1002, 584, 212, 25}, ui::textSecondary, 12.0F, true,
            StringAlignmentFar);
        rounded(graphics, {50, 616, 1164, 8}, 4.0F, {8,12,18}, ui::panelOutline, 1.0F);
        SolidBrush progressBrush(gdip(ui::signalYellow));
        graphics.FillRectangle(&progressBrush, 51.0F, 617.0F, 1162.0F * progress, 6.0F);
        for (std::size_t index = 0; index < eventLog_.size(); ++index) {
            const float y = 634.0F + static_cast<float>(index) * 13.0F;
            text(graphics, eventLog_[index],
                {52, y, 1040, 15}, index + 1 == eventLog_.size() ?
                    ui::textPrimary : ui::textMuted, 10.0F, index + 1 == eventLog_.size());
        }
        button(graphics, {1096, 24, 126, 38}, paused_ ? "RESUME" : "PAUSE",
            paused_, true, 12.0F);

        if (paused_) {
            SolidBrush veil(gdip({3,6,11}, 210));
            graphics.FillRectangle(&veil, 0, 0, kWidth, kHeight);
            panel(graphics, {420, 260, 440, 190});
            text(graphics, "ROUND PAUSED", {460, 286, 360, 42},
                ui::textPrimary, 29.0F, true, StringAlignmentCenter);
            text(graphics, "The committed plans remain unchanged.",
                {460, 340, 360, 28}, ui::textSecondary, 13.0F, false,
                StringAlignmentCenter);
            button(graphics, {530, 392, 220, 44}, "RESUME", true, true, 14.0F);
        }
    }

    void renderRoundBreak(Graphics& graphics)
    {
        backdrop(graphics, arena_);
        panel(graphics, {240, 112, 800, 500});
        text(graphics, "ROUND " + std::to_string(round_) + " COMPLETE",
            {300, 158, 680, 54}, ui::textPrimary, 38.0F, true, StringAlignmentCenter);
        text(graphics, std::string(kFighters[static_cast<std::size_t>(fighters_[0])].name) +
            "     " + std::to_string(roundWins_[0]) + "  :  " +
            std::to_string(roundWins_[1]) + "     " +
            kFighters[static_cast<std::size_t>(fighters_[1])].name,
            {300, 250, 680, 50}, ui::signalYellow, 21.0F, true, StringAlignmentCenter);
        text(graphics, drawnRounds_ > 0 ?
            "A drawn round still consumes one of the three match rounds." :
            "Both fighters must commit a fresh eight-cell plan for the next round.",
            {320, 330, 640, 36}, ui::textSecondary, 16.0F, false, StringAlignmentCenter);
        button(graphics, {440, 432, 400, 72}, "PLAN ROUND " + std::to_string(round_ + 1),
            true, true, 19.0F);
        text(graphics, "ENTER: CONTINUE",
            {440, 526, 400, 26}, ui::textMuted, 12.0F, true, StringAlignmentCenter);
    }

    void renderResult(Graphics& graphics)
    {
        backdrop(graphics, arena_);
        panel(graphics, {220, 90, 840, 540});
        const bool draw = roundWins_[0] == roundWins_[1];
        const int winner = roundWins_[0] > roundWins_[1] ? 0 : 1;
        text(graphics, draw ? "MATCH DRAW" :
            std::string(kFighters[static_cast<std::size_t>(fighters_[winner])].name) + " WINS",
            {280, 130, 720, 80}, ui::textPrimary, 48.0F, true, StringAlignmentCenter);
        text(graphics, "BEST OF THREE", {330, 226, 620, 28},
            ui::signalYellow, 15.0F, true, StringAlignmentCenter);
        text(graphics, std::to_string(roundWins_[0]) + "  :  " + std::to_string(roundWins_[1]),
            {330, 270, 620, 76}, ui::textPrimary, 52.0F, true, StringAlignmentCenter);
        text(graphics, "DRAWS  " + std::to_string(drawnRounds_) +
            "     PROFILE  " + std::to_string(profileWins_) + " W  /  " +
            std::to_string(profileLosses_) + " L",
            {330, 360, 620, 30}, ui::textSecondary, 14.0F, true, StringAlignmentCenter);
        button(graphics, {330, 436, 290, 64}, "REMATCH", true, true, 17.0F);
        button(graphics, {660, 436, 290, 64}, "NEW MATCH", false, true, 17.0F);
        button(graphics, {530, 526, 220, 42}, "MAIN MENU", false, true, 13.0F);
    }

    void mouseDown(float x, float y)
    {
        if (screen_ == Screen::Title) {
            if (inside({772,220,412,82}, x, y)) {
                mode_ = MatchMode::Arcade;
                activePlanner_ = 0;
                screen_ = Screen::Select;
            } else if (inside({772,326,412,82}, x, y)) {
                mode_ = MatchMode::Versus;
                activePlanner_ = 0;
                screen_ = Screen::Select;
            } else if (inside({772,432,412,58}, x, y)) {
                PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            }
            return;
        }

        if (screen_ == Screen::Select) {
            if (inside({62,104,240,48}, x, y)) activePlanner_ = 0;
            else if (inside({314,104,240,48}, x, y) && mode_ == MatchMode::Versus) activePlanner_ = 1;
            else if (inside({62,636,150,40}, x, y)) screen_ = Screen::Title;
            else if (inside({148,573,42,42}, x, y)) arena_ = (arena_ + 8) % 9;
            else if (inside({744,573,42,42}, x, y)) arena_ = (arena_ + 1) % 9;
            else if (inside({936,573,250,52}, x, y)) newMatch();
            else {
                constexpr float left = 62.0F;
                constexpr float top = 170.0F;
                constexpr float tileWidth = 183.0F;
                constexpr float tileHeight = 72.0F;
                constexpr float gapX = 12.0F;
                constexpr float gapY = 8.0F;
                for (std::size_t index = 0; index < kFighters.size(); ++index) {
                    const int column = static_cast<int>(index % 6);
                    const int row = static_cast<int>(index / 6);
                    const Rect tile{left + column * (tileWidth + gapX),
                        top + row * (tileHeight + gapY), tileWidth, tileHeight};
                    if (inside(tile, x, y)) {
                        if (activePlanner_ == 0 || mode_ == MatchMode::Versus)
                            fighters_[activePlanner_] = static_cast<int>(index);
                        break;
                    }
                }
            }
            return;
        }

        if (screen_ == Screen::Plan) {
            if (inside({62,104,252,52}, x, y)) activePlanner_ = 0;
            else if (inside({328,104,252,52}, x, y) && mode_ == MatchMode::Versus) activePlanner_ = 1;
            else if (inside({62,626,150,40}, x, y)) screen_ = Screen::Select;
            else if (inside({866,536,320,68}, x, y) && plansReady()) startRound();
            else if (inside({786,414,154,48}, x, y)) clearSelectedAction();
            else if (mode_ == MatchMode::Versus &&
                inside({328,104,252,52}, x, y)) activePlanner_ = 1;
            else if (inside({86,414,210,48}, x, y)) assignAction(CombatAction::Hand);
            else if (inside({316,414,210,48}, x, y)) assignAction(CombatAction::Foot);
            else if (inside({546,414,210,48}, x, y)) assignAction(CombatAction::Guard);
            else {
                for (int slot = 0; slot < 8; ++slot) {
                    const Rect cell{50.0F + slot * 148.0F, 210.0F, 140.0F, 112.0F};
                    if (inside(cell, x, y)) {
                        selectedCell_ = slot;
                        break;
                    }
                }
            }
            return;
        }

        if (screen_ == Screen::Fight) {
            if (inside({1096,24,126,38}, x, y) ||
                (paused_ && inside({530,392,220,44}, x, y))) paused_ = !paused_;
            return;
        }

        if (screen_ == Screen::RoundBreak) {
            if (inside({440,432,400,72}, x, y)) startNextRound();
            return;
        }

        if (screen_ == Screen::Result) {
            if (inside({330,436,290,64}, x, y)) newMatch();
            else if (inside({660,436,290,64}, x, y)) screen_ = Screen::Select;
            else if (inside({530,526,220,42}, x, y)) screen_ = Screen::Title;
        }
    }

    void keyDown(WPARAM key)
    {
        if (screen_ == Screen::Title) {
            if (key == VK_RETURN || key == '1') {
                mode_ = MatchMode::Arcade;
                screen_ = Screen::Select;
            } else if (key == '2') {
                mode_ = MatchMode::Versus;
                screen_ = Screen::Select;
            } else if (key == VK_ESCAPE) PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }

        if (screen_ == Screen::Select) {
            if (key == VK_ESCAPE) screen_ = Screen::Title;
            else if (key == VK_TAB && mode_ == MatchMode::Versus) activePlanner_ = 1 - activePlanner_;
            else if (key == VK_LEFT) fighters_[activePlanner_] =
                (fighters_[activePlanner_] + static_cast<int>(kFighters.size()) - 1) %
                    static_cast<int>(kFighters.size());
            else if (key == VK_RIGHT) fighters_[activePlanner_] =
                (fighters_[activePlanner_] + 1) % static_cast<int>(kFighters.size());
            else if (key == 'A') arena_ = (arena_ + 8) % 9;
            else if (key == 'D') arena_ = (arena_ + 1) % 9;
            else if (key == VK_RETURN) newMatch();
            return;
        }

        if (screen_ == Screen::Plan) {
            if (key == VK_ESCAPE) screen_ = Screen::Select;
            else if (key == VK_TAB && mode_ == MatchMode::Versus) activePlanner_ = 1 - activePlanner_;
            else if (key == VK_LEFT) selectedCell_ = (selectedCell_ + 7) % 8;
            else if (key == VK_RIGHT) selectedCell_ = (selectedCell_ + 1) % 8;
            else if (key == '1') assignAction(CombatAction::Hand);
            else if (key == '2') assignAction(CombatAction::Foot);
            else if (key == '3') assignAction(CombatAction::Guard);
            else if (key == VK_DELETE || key == VK_BACK) clearSelectedAction();
            else if (key == VK_RETURN && plansReady()) startRound();
            return;
        }

        if (screen_ == Screen::Fight) {
            if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN) paused_ = !paused_;
            return;
        }

        if (screen_ == Screen::RoundBreak) {
            if (key == VK_RETURN) startNextRound();
            return;
        }

        if (screen_ == Screen::Result) {
            if (key == 'R' || key == VK_RETURN) newMatch();
            else if (key == VK_ESCAPE) screen_ = Screen::Title;
        }
    }
};

int runSelfTest()
{
    try {
        ProceduralCombat::Plan guarded{};
        guarded.fill(CombatAction::Guard);
        ProceduralCombatConfig config{};
        config.player_one = {"TEST-ONE", 1000, 68, 82, 7, 100};
        config.player_two = {"TEST-TWO", 1000, 68, 82, 7, 100};
        config.arena_width = 1280;
        config.player_one_start_x = 360;
        config.player_two_start_x = 920;
        config.min_cell_seconds = 5;
        config.max_cell_seconds = 5;
        config.seed = 0x50545242u;

        ProceduralCombat first;
        ProceduralCombat second;
        first.start(config, guarded, guarded);
        second.start(config, guarded, guarded);
        first.step_ticks(2400);
        second.step_ticks(2400);

        if (!first.finished() || first.completed_cells() != 8 ||
            first.player_one().health != 1000 || first.player_two().health != 1000)
            return 1;
        if (first.player_one().health != second.player_one().health ||
            first.player_two().health != second.player_two().health ||
            first.player_one().x != second.player_one().x ||
            first.player_two().x != second.player_two().x)
            return 2;
        if (!validateMotionLibrary()) return 3;
        return 0;
    } catch (...) {
        return 4;
    }
}

} // namespace potreby::windows_host

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    const std::wstring commandLine = GetCommandLineW();
    if (commandLine.find(L"--self-test") != std::wstring::npos)
        return potreby::windows_host::runSelfTest();

    potreby::windows_host::App app;
    return app.run(instance, showCommand);
}
