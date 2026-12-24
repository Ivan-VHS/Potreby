#include "potreby/audio.hpp"
#include "potreby/presentation.hpp"
#include "potreby/runtime.hpp"

#include <array>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_fixed_step_ignores_render_cadence() {
    using namespace std::chrono_literals;
    potreby::FixedStepAccumulator sixty_fps;
    potreby::FixedStepAccumulator one_twenty_fps;
    std::uint32_t ticks_a = 0;
    std::uint32_t ticks_b = 0;
    (void)sixty_fps.advance(1s, [&] { ++ticks_a; });
    for (int index = 0; index < 40; ++index) {
        (void)one_twenty_fps.advance(8333334ns, [&] { ++ticks_b; });
    }
    for (int index = 0; index < 80; ++index) {
        (void)one_twenty_fps.advance(8333333ns, [&] { ++ticks_b; });
    }
    require(ticks_a == 60 && ticks_b == 60,
            "60 Hz simulation tick count must not depend on render cadence");
    require(sixty_fps.remainder_scaled() == one_twenty_fps.remainder_scaled(),
            "Equivalent elapsed time must leave an equivalent accumulator remainder");
}

void test_input_normalization() {
    const auto neutral = potreby::normalize_input({true, true, true, false});
    require(!neutral.move_left && !neutral.move_right && neutral.attack,
            "Opposing movement directions should cancel");
    const auto guard = potreby::normalize_input({false, false, true, true});
    require(!guard.attack && guard.block, "Block should win over simultaneous attack input");
}

void test_prng_version_and_repeatability() {
    potreby::DeterministicRng one(42);
    potreby::DeterministicRng two(42);
    require(one.algorithm_version() == 1, "PRNG algorithm version must be explicit");
    for (int index = 0; index < 100; ++index) {
        require(one.next_u32() == two.next_u32(), "Same PRNG seed must yield the same sequence");
    }
}

void test_pixel_canvas_and_disabled_optical_pass() {
    potreby::PixelCanvas canvas(5, 5);
    canvas.clear(0x808080ffU);
    const auto original = canvas.pixel(0, 0);
    potreby::OpticalPassConfig disabled{};
    potreby::apply_optical_pass(canvas, disabled);
    require(canvas.pixel(0, 0) == original, "Optical pass must be disabled by default");
    require(potreby::helios_44m_layer().id == "helios_44m", "Helios lens layer ID mismatch");
    require(potreby::industar_50_layer().id == "industar_50", "Industar lens layer ID mismatch");
    potreby::OpticalPassConfig enabled{true, potreby::LensProfile::Industar50};
    potreby::apply_optical_pass(canvas, enabled);
    require(canvas.pixel(0, 0) != original, "Enabled optical pass should apply a pixel-space vignette");
    require(canvas.pixel(2, 2) == original, "Optical pass should preserve the center pixel");
}

void test_audio_envelope_and_integer_mixer() {
    potreby::Pcm16Clip clip{48000, 1, {1000, 2000, 3000, 4000}};
    potreby::AudioEnvelope envelope{1, 1, 32767, 32767};
    const std::array voices{potreby::AudioVoice{&clip, 0, 32767, envelope}};
    const auto mixed = potreby::AudioMixer{}.mix(voices, 0, 4, 2);
    require(mixed.size() == 8, "Mono PCM clip should duplicate into stereo output");
    require(mixed[0] == 1000 && mixed[1] == 1000, "Full-scale envelope should preserve first sample");
    require(mixed[6] == 0 && mixed[7] == 0,
            "Release envelope should reach silence at the end of the clip");
}

} // namespace

int main() {
    try {
        test_fixed_step_ignores_render_cadence();
        test_input_normalization();
        test_prng_version_and_repeatability();
        test_pixel_canvas_and_disabled_optical_pass();
        test_audio_envelope_and_integer_mixer();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby runtime tests passed.\n";
    return 0;
}
