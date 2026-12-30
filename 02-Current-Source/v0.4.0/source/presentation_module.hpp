#pragma once

#include "presentation_module_api.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace potreby {

struct PresentationProfile final {
    std::string moduleId;
    std::array<std::uint8_t, 3> accentRgb{};
    std::array<std::uint8_t, 3> impactRgb{};
    std::uint16_t maximumScreenShakePixels{0};
};

class PresentationModule final {
public:
    PresentationModule() = default;
    ~PresentationModule();

    PresentationModule(const PresentationModule&) = delete;
    PresentationModule& operator=(const PresentationModule&) = delete;
    PresentationModule(PresentationModule&&) = delete;
    PresentationModule& operator=(PresentationModule&&) = delete;

    [[nodiscard]] bool load(
        const std::filesystem::path& dllPath,
        const std::string& expectedSha256,
        std::string* error = nullptr);

    [[nodiscard]] bool close(std::string* error = nullptr);
    [[nodiscard]] bool isLoaded() const noexcept;
    [[nodiscard]] const PresentationProfile* profile() const noexcept;

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace potreby
