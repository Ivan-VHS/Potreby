#include "presentation_module.hpp"
#include "reaper/sha256.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool fileSha256(const char* path, char output[65])
{
    std::FILE* file = std::fopen(path, "rb");
    if (file == nullptr) return false;
    ReaperSha256Context digest;
    reaper_sha256_init(&digest);
    std::array<unsigned char, 8192u> buffer{};
    std::size_t count = 0u;
    while ((count = std::fread(buffer.data(), 1u, buffer.size(), file)) != 0u) {
        if (!reaper_sha256_update(&digest, buffer.data(), count)) {
            (void)std::fclose(file);
            return false;
        }
    }
    const bool readOk = std::ferror(file) == 0;
    (void)std::fclose(file);
    if (!readOk) return false;
    std::array<unsigned char, 32u> bytes{};
    reaper_sha256_final(&digest, bytes.data());
    reaper_sha256_hex(bytes.data(), output);
    return true;
}
} // namespace

int main(int argc, char** argv)
{
    require(argc == 2, "test requires the built presentation DLL path");
    char digest[65]{};
    require(fileSha256(argv[1], digest), "presentation DLL SHA-256 should be readable");

    potreby::PresentationModule module;
    std::string error;
    require(!module.load(argv[1], std::string(64, '0'), &error),
            "incorrect DLL hash pin must be rejected");
    require(!module.isLoaded(), "rejected DLL must not publish a profile");

    require(module.load(argv[1], digest, &error), "pinned presentation DLL should load");
    require(module.isLoaded(), "loaded DLL should report ready");
    const auto* profile = module.profile();
    require(profile != nullptr, "module should expose a visual profile");
    require(profile->moduleId == "fixture.no-combat", "module identity should be retained");
    require(profile->accentRgb == std::array<std::uint8_t, 3>{255u, 230u, 0u},
            "accent palette should be copied");
    require(profile->impactRgb == std::array<std::uint8_t, 3>{255u, 96u, 64u},
            "impact palette should be copied");
    require(profile->maximumScreenShakePixels == 8u,
            "screen-shake cap should be copied");
    require(module.close(&error), "presentation DLL should unload");
    require(!module.isLoaded() && module.profile() == nullptr,
            "unload should clear the profile");

    std::cout << "POTREBY_PRESENTATION_DLL:PASS\n";
    return 0;
}
