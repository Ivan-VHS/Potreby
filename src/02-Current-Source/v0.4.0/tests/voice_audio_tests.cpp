#include "voice_audio.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using potreby::audio::VoiceAudio;
using potreby::audio::VoiceStyle;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void create_clip(const std::filesystem::path& path)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary);
    file << "fixture";
}

void test_voice_bank_discovers_both_pitch_registers()
{
    const auto root = std::filesystem::temp_directory_path() /
        "potreby-voice-audio-tests";
    std::error_code error;
    std::filesystem::remove_all(root, error);

    create_clip(root / "lines" / "male" / "line_002.ogg");
    create_clip(root / "lines" / "male" / "line_001.ogg");
    create_clip(root / "lines" / "female" / "line_001.ogg");

    VoiceAudio voices;
    require(voices.open(root), "both low and high registers should be discovered");
    require(voices.ready(), "a complete pair of voice banks should be ready");
    require(voices.clip_count(VoiceStyle::Male) == 2U,
            "low register clips should be counted");
    require(voices.clip_count(VoiceStyle::Female) == 1U,
            "high register clips should be counted");

    std::filesystem::remove_all(root, error);
}

void test_player_slots_have_documented_default_registers()
{
    require(VoiceAudio::style_for_player(0U) == VoiceStyle::Male,
            "player one should default to the lower register");
    require(VoiceAudio::style_for_player(1U) == VoiceStyle::Female,
            "player two should default to the higher register");
}

void test_incomplete_bank_stays_silent_and_safe()
{
    const auto root = std::filesystem::temp_directory_path() /
        "potreby-voice-audio-incomplete";
    std::error_code error;
    std::filesystem::remove_all(root, error);
    create_clip(root / "lines" / "male" / "line_001.ogg");

    VoiceAudio voices;
    require(!voices.open(root), "a one-sided bank must not report ready");
    require(!voices.ready(), "missing high-register clips must stay unavailable");
    voices.set_enabled(false);
    require(!voices.enabled(), "voice toggle must preserve the disabled state");

    std::filesystem::remove_all(root, error);
}

} // namespace

int main()
{
    try {
        test_voice_bank_discovers_both_pitch_registers();
        test_player_slots_have_documented_default_registers();
        test_incomplete_bank_stays_silent_and_safe();
        std::cout << "POTREBY VOICE AUDIO TESTS PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "POTREBY VOICE AUDIO TESTS FAIL: " << error.what() << '\n';
        return 1;
    }
}
