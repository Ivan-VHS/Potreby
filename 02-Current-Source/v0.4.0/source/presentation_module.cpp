#include "presentation_module.hpp"

#include "reaper/native_module.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <utility>

namespace potreby {
namespace {

using EntryPoint = const PotrebyPresentationProfileV1* (*)();

void setError(std::string* target, const char* message)
{
    if (target != nullptr) {
        *target = message != nullptr ? message : "";
    }
}

bool validDigest(const std::string& digest)
{
    if (digest.size() != REAPER_NATIVE_MODULE_SHA256_LENGTH) {
        return false;
    }
    return std::all_of(digest.begin(), digest.end(), [](unsigned char value) {
        return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
    });
}

bool validModuleId(const char (&id)[POTREBY_PRESENTATION_MODULE_ID_CAPACITY])
{
    const auto* end = static_cast<const char*>(
        std::memchr(id, '\0', POTREBY_PRESENTATION_MODULE_ID_CAPACITY));
    if (end == nullptr || end == id) {
        return false;
    }
    for (auto* cursor = id; cursor != end; ++cursor) {
        const auto value = static_cast<unsigned char>(*cursor);
        const bool letter = (value >= 'a' && value <= 'z')
            || (value >= 'A' && value <= 'Z');
        const bool digit = value >= '0' && value <= '9';
        if (!letter && !digit && value != '.' && value != '_' && value != '-') {
            return false;
        }
    }
    return true;
}

} // namespace

struct PresentationModule::State final {
    ReaperNativeModule module{};
    PresentationProfile profile;
};

PresentationModule::~PresentationModule()
{
    (void)close();
}

bool PresentationModule::load(
    const std::filesystem::path& dllPath,
    const std::string& expectedSha256,
    std::string* error)
{
    if (state_ != nullptr) {
        setError(error, "a presentation module is already loaded");
        return false;
    }
    if (dllPath.empty() || !dllPath.is_absolute() || !validDigest(expectedSha256)) {
        setError(error, "an absolute DLL path and lowercase SHA-256 pin are required");
        return false;
    }

    const auto utf8Path = dllPath.u8string();
    const auto* pathBytes = reinterpret_cast<const char*>(utf8Path.c_str());
    std::array<char, REAPER_NATIVE_MODULE_PATH_CAPACITY> errorText{};
    std::array<char, REAPER_NATIVE_MODULE_SHA256_LENGTH + 1u> digest{};
    std::memcpy(digest.data(), expectedSha256.data(), REAPER_NATIVE_MODULE_SHA256_LENGTH);

    auto candidate = std::make_unique<State>();
    if (!reaper_native_module_open(
            &candidate->module, pathBytes, digest.data(),
            errorText.data(), errorText.size())) {
        setError(error, errorText.data());
        return false;
    }

    void* symbol = reaper_native_module_symbol(
        &candidate->module, POTREBY_PRESENTATION_ENTRYPOINT,
        errorText.data(), errorText.size());
    if (symbol == nullptr) {
        (void)reaper_native_module_close(&candidate->module);
        setError(error, errorText.data());
        return false;
    }

    EntryPoint entrypoint = nullptr;
    static_assert(sizeof(entrypoint) == sizeof(symbol),
        "the host ABI requires equal-sized function and data pointers");
    std::memcpy(&entrypoint, &symbol, sizeof(entrypoint));
    const auto* descriptor = entrypoint();
    if (descriptor == nullptr
        || descriptor->abi_version != POTREBY_PRESENTATION_ABI_VERSION
        || descriptor->struct_size < sizeof(PotrebyPresentationProfileV1)
        || descriptor->flags != POTREBY_PRESENTATION_FLAG_ONLY
        || !validModuleId(descriptor->module_id)
        || descriptor->maximum_screen_shake_pixels > 12u) {
        (void)reaper_native_module_close(&candidate->module);
        setError(error, "DLL must provide the presentation-only ABI v1 profile with a valid bounded descriptor");
        return false;
    }

    candidate->profile.moduleId.assign(descriptor->module_id);
    std::copy_n(descriptor->accent_rgb, 3u, candidate->profile.accentRgb.begin());
    std::copy_n(descriptor->impact_rgb, 3u, candidate->profile.impactRgb.begin());
    candidate->profile.maximumScreenShakePixels = descriptor->maximum_screen_shake_pixels;
    state_ = std::move(candidate);
    setError(error, "");
    return true;
}

bool PresentationModule::close(std::string* error)
{
    if (state_ == nullptr) {
        setError(error, "");
        return true;
    }
    if (!reaper_native_module_close(&state_->module)) {
        setError(error, "Reaper could not unload the presentation DLL");
        return false;
    }
    state_.reset();
    setError(error, "");
    return true;
}

bool PresentationModule::isLoaded() const noexcept
{
    return state_ != nullptr && state_->module.handle != nullptr;
}

const PresentationProfile* PresentationModule::profile() const noexcept
{
    return state_ != nullptr ? &state_->profile : nullptr;
}

} // namespace potreby
