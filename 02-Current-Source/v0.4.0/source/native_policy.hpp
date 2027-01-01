#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <chrono>
#include <filesystem>
#include <memory>
#include <string>

namespace potreby::ai {

inline constexpr std::size_t kNativePolicyFeatureCount = 28;
inline constexpr std::size_t kNativePolicyOutputCount = kCombatCellCount * 3;

struct NativePolicyObservation {
    int distance_units = 560;
    int own_health_permille = 1000;
    int opponent_health_permille = 1000;
    int difficulty = 1;
    ProceduralCombat::Plan observed_opponent_plan{};
};

using NativePolicyFeatures = std::array<float, kNativePolicyFeatureCount>;

[[nodiscard]] NativePolicyFeatures make_native_policy_features(
    const NativePolicyObservation& observation) noexcept;

enum class NativePolicyStatus {
    Ready,
    Disabled,
    Loading,
    Busy,
    TimedOut,
    Unavailable,
    InvalidOutput,
    Failed
};

struct NativePolicyPrediction {
    NativePolicyStatus status = NativePolicyStatus::Unavailable;
    ProceduralCombat::Plan plan{};
    std::string message;

    [[nodiscard]] bool succeeded() const noexcept
    {
        return status == NativePolicyStatus::Ready;
    }
};

struct NativePolicyConfig {
    std::filesystem::path model_path;
    std::chrono::milliseconds deadline{12};
    int intra_op_threads = 1;

    [[nodiscard]] static NativePolicyConfig from_environment();
};

class NativePolicyWorker {
public:
    explicit NativePolicyWorker(
        NativePolicyConfig config = NativePolicyConfig::from_environment());
    ~NativePolicyWorker();

    NativePolicyWorker(const NativePolicyWorker&) = delete;
    NativePolicyWorker& operator=(const NativePolicyWorker&) = delete;
    NativePolicyWorker(NativePolicyWorker&&) = delete;
    NativePolicyWorker& operator=(NativePolicyWorker&&) = delete;

    // Inference is executed by a dedicated worker. The caller waits only for
    // the configured planning deadline; late results are discarded by the
    // caller and never enter the fixed-step combat loop.
    [[nodiscard]] NativePolicyPrediction predict(
        const NativePolicyObservation& observation);

    [[nodiscard]] bool available() const noexcept;
    [[nodiscard]] bool enabled() const noexcept;
    [[nodiscard]] std::string last_error() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace potreby::ai
