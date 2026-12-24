#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Options {
    std::string output = "potreby-preview.wav";
    std::uint32_t sample_rate = 22050;
    std::uint32_t frequency_hz = 440;
    std::uint32_t duration_ms = 180;
    std::int32_t amplitude = 12000;
};

void write_u16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xffU));
    out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xffU));
}

void write_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xffU));
    out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xffU));
    out.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xffU));
    out.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xffU));
}

std::int32_t triangle_sample(std::uint32_t phase) {
    const std::uint32_t position = phase >> 16U;
    if (position < 32768U) {
        return static_cast<std::int32_t>(position * 2U) - 32768;
    }
    return 98303 - static_cast<std::int32_t>(position * 2U);
}

std::vector<std::int16_t> synthesize(const Options& options) {
    const std::uint64_t frame_count_wide =
        (static_cast<std::uint64_t>(options.sample_rate) * options.duration_ms) / 1000U;
    const auto frame_count = static_cast<std::size_t>(frame_count_wide);
    const std::uint32_t phase_step = static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(options.frequency_hz) << 32U) / options.sample_rate
    );
    const std::size_t attack_frames = std::max<std::size_t>(
        1U, static_cast<std::size_t>(options.sample_rate) * 5U / 1000U
    );

    std::vector<std::int16_t> samples;
    samples.reserve(frame_count);
    std::uint32_t phase = 0;

    for (std::size_t index = 0; index < frame_count; ++index) {
        const std::int32_t attack = static_cast<std::int32_t>(std::min<std::uint64_t>(
            32767U,
            (static_cast<std::uint64_t>(index + 1U) * 32767U) / attack_frames
        ));
        const std::int32_t decay = static_cast<std::int32_t>(
            (static_cast<std::uint64_t>(frame_count - index) * 32767U) / frame_count
        );
        const std::int32_t envelope = std::min(attack, decay);
        const std::int64_t shaped =
            static_cast<std::int64_t>(triangle_sample(phase)) * envelope * options.amplitude;
        const std::int64_t denominator = 32767LL * 32767LL;
        const std::int64_t sample = shaped / denominator;
        samples.push_back(static_cast<std::int16_t>(std::clamp<std::int64_t>(
            sample, std::numeric_limits<std::int16_t>::min(),
            std::numeric_limits<std::int16_t>::max()
        )));
        phase += phase_step;
    }
    return samples;
}

std::vector<std::uint8_t> make_wave(const Options& options) {
    const std::vector<std::int16_t> samples = synthesize(options);
    const std::uint64_t data_size_wide = static_cast<std::uint64_t>(samples.size()) * 2U;
    if (data_size_wide > std::numeric_limits<std::uint32_t>::max() - 36U) {
        throw std::runtime_error("WAV output exceeds the RIFF size limit");
    }
    const auto data_size = static_cast<std::uint32_t>(data_size_wide);
    const std::uint32_t byte_rate = options.sample_rate * 2U;

    std::vector<std::uint8_t> bytes;
    bytes.reserve(static_cast<std::size_t>(data_size) + 44U);
    const auto fourcc = [&bytes](std::string_view value) {
        for (const char character : value) {
            bytes.push_back(static_cast<std::uint8_t>(character));
        }
    };

    fourcc("RIFF");
    write_u32(bytes, data_size + 36U);
    fourcc("WAVE");
    fourcc("fmt ");
    write_u32(bytes, 16U);
    write_u16(bytes, 1U); // PCM
    write_u16(bytes, 1U); // mono
    write_u32(bytes, options.sample_rate);
    write_u32(bytes, byte_rate);
    write_u16(bytes, 2U); // block align
    write_u16(bytes, 16U); // bits per sample
    fourcc("data");
    write_u32(bytes, data_size);
    for (const std::int16_t sample : samples) {
        write_u16(bytes, static_cast<std::uint16_t>(sample));
    }
    return bytes;
}

bool parse_positive(std::string_view text, std::uint32_t& value) {
    if (text.empty()) return false;
    std::uint64_t parsed = 0;
    for (const char character : text) {
        if (character < '0' || character > '9') return false;
        const std::uint64_t digit = static_cast<std::uint64_t>(character - '0');
        const std::uint64_t limit = std::numeric_limits<std::uint32_t>::max();
        if (parsed > (limit - digit) / 10U) return false;
        parsed = parsed * 10U + digit;
    }
    if (parsed == 0U) return false;
    value = static_cast<std::uint32_t>(parsed);
    return true;
}

bool parse_options(int argc, char** argv, Options& options, bool& self_test) {
    self_test = false;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--self-test") {
            self_test = true;
            continue;
        }
        if (argument == "--help" || argument == "-h") {
            std::cout << "Usage: potreby_wav_synth [--output FILE] [--frequency HZ] "
                         "[--sample-rate HZ] [--duration-ms MS] [--self-test]\n";
            return false;
        }
        if (index + 1 >= argc) {
            throw std::runtime_error("missing value for " + std::string(argument));
        }
        const std::string_view value(argv[++index]);
        if (argument == "--output") {
            if (value.empty()) throw std::runtime_error("output path cannot be empty");
            options.output = value;
        } else if (argument == "--frequency") {
            if (!parse_positive(value, options.frequency_hz)) throw std::runtime_error("invalid frequency");
        } else if (argument == "--sample-rate") {
            if (!parse_positive(value, options.sample_rate)) throw std::runtime_error("invalid sample rate");
        } else if (argument == "--duration-ms") {
            if (!parse_positive(value, options.duration_ms)) throw std::runtime_error("invalid duration");
        } else {
            throw std::runtime_error("unknown option: " + std::string(argument));
        }
    }

    if (options.sample_rate < 8000U || options.sample_rate > 192000U) {
        throw std::runtime_error("sample rate must be between 8000 and 192000 Hz");
    }
    if (options.frequency_hz < 20U || options.frequency_hz >= options.sample_rate / 2U) {
        throw std::runtime_error("frequency must be >= 20 Hz and below Nyquist");
    }
    if (options.duration_ms < 10U || options.duration_ms > 10000U) {
        throw std::runtime_error("duration must be between 10 and 10000 ms");
    }
    return true;
}

void self_test() {
    Options options;
    options.duration_ms = 40U;
    const auto first = make_wave(options);
    const auto second = make_wave(options);
    if (first != second) throw std::runtime_error("synthesis is not deterministic");
    if (first.size() < 44U || first[0] != 'R' || first[1] != 'I' ||
        first[2] != 'F' || first[3] != 'F' || first[8] != 'W' ||
        first[9] != 'A' || first[10] != 'V' || first[11] != 'E') {
        throw std::runtime_error("invalid RIFF/WAVE header");
    }
    if (first.size() != 44U + (options.sample_rate * options.duration_ms / 1000U) * 2U) {
        throw std::runtime_error("unexpected PCM payload size");
    }
    std::cout << "POTREBY_WAV_SYNTH_SELF_TEST: PASS\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        Options options;
        bool run_self_test = false;
        if (!parse_options(argc, argv, options, run_self_test)) return 0;
        if (run_self_test) {
            self_test();
            return 0;
        }

        const auto bytes = make_wave(options);
        std::ofstream output(options.output, std::ios::binary);
        if (!output) throw std::runtime_error("cannot open output file: " + options.output);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!output) throw std::runtime_error("failed while writing WAV file: " + options.output);
        std::cout << "Wrote " << bytes.size() << " bytes to " << options.output << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "potreby_wav_synth: " << error.what() << "\n";
        return 2;
    }
}
