#include "native_policy.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <future>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>

#ifndef POTREBY_HAS_ONNXRUNTIME
#define POTREBY_HAS_ONNXRUNTIME 0
#endif

#if POTREBY_HAS_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace potreby::ai {
namespace {

int clamp_deadline(int value) noexcept
{
    return std::clamp(value, 1, 250);
}

float clamp_feature(int value, int maximum) noexcept
{
    if (maximum <= 0) return 0.0F;
    return std::clamp(static_cast<float>(value) /
                      static_cast<float>(maximum), 0.0F, 1.0F);
}

NativePolicyPrediction failed_prediction(NativePolicyStatus status,
                                         std::string message)
{
    NativePolicyPrediction result;
    result.status = status;
    result.message = std::move(message);
    return result;
}

} // namespace

NativePolicyFeatures make_native_policy_features(
    const NativePolicyObservation& observation) noexcept
{
    NativePolicyFeatures features{};
    features[0] = clamp_feature(observation.distance_units, 1280);
    features[1] = clamp_feature(observation.own_health_permille, 1000);
    features[2] = clamp_feature(observation.opponent_health_permille, 1000);
    features[3] = clamp_feature(observation.difficulty, 2);

    constexpr std::size_t first_plan_feature = 4;
    for (std::size_t slot = 0; slot < kCombatCellCount; ++slot) {
        std::size_t action = 2;
        switch (observation.observed_opponent_plan[slot]) {
        case CombatAction::Hand: action = 0; break;
        case CombatAction::Foot: action = 1; break;
        case CombatAction::Guard: action = 2; break;
        default: action = 2; break;
        }
        features[first_plan_feature + slot * 3 + action] = 1.0F;
    }
    return features;
}

NativePolicyConfig NativePolicyConfig::from_environment()
{
    NativePolicyConfig config;
    if (const char* value = std::getenv("POTREBY_ONNX_POLICY_MODEL");
        value != nullptr && *value != '\0') {
        config.model_path = value;
    }
    if (const char* value = std::getenv("POTREBY_ONNX_POLICY_TIMEOUT_MS");
        value != nullptr && *value != '\0') {
        char* end = nullptr;
        const long parsed = std::strtol(value, &end, 10);
        if (end != value && end != nullptr && *end == '\0') {
            config.deadline = std::chrono::milliseconds{
                clamp_deadline(static_cast<int>(std::clamp(
                    parsed, 1L, 250L)))};
        }
    }
    return config;
}

struct NativePolicyWorker::Impl {
    struct WorkItem {
        NativePolicyFeatures features{};
        std::promise<NativePolicyPrediction> completion;
    };

    explicit Impl(NativePolicyConfig value)
        : config(std::move(value))
    {
        const auto bounded_deadline =
            std::clamp<std::chrono::milliseconds::rep>(
                config.deadline.count(), 1, 250);
        config.deadline = std::chrono::milliseconds{bounded_deadline};
        config.intra_op_threads = std::clamp(config.intra_op_threads, 1, 16);
#if POTREBY_HAS_ONNXRUNTIME
        if (!config.model_path.empty()) {
            worker = std::jthread([this](std::stop_token stop) {
                run(stop);
            });
        }
#else
        if (!config.model_path.empty()) {
            set_error("Potreby was built without ONNX Runtime support");
        }
#endif
    }

    ~Impl()
    {
#if POTREBY_HAS_ONNXRUNTIME
        if (worker.joinable()) {
            worker.request_stop();
            condition.notify_all();
        }
#endif
    }

    NativePolicyConfig config;
    std::atomic_bool ready{false};
    std::atomic_bool busy{false};
    mutable std::mutex state_mutex;
    std::string error;
    std::mutex queue_mutex;
    std::condition_variable condition;
    std::optional<WorkItem> pending;
#if POTREBY_HAS_ONNXRUNTIME
    std::jthread worker;
#endif

    void set_error(std::string value)
    {
        std::lock_guard lock(state_mutex);
        error = std::move(value);
    }

    std::string get_error() const
    {
        std::lock_guard lock(state_mutex);
        return error;
    }

#if POTREBY_HAS_ONNXRUNTIME
    void run(std::stop_token stop)
    {
        try {
            Ort::Env environment{ORT_LOGGING_LEVEL_WARNING, "PotrebyNativePolicy"};
            Ort::SessionOptions options;
            options.SetIntraOpNumThreads(std::max(1, config.intra_op_threads));
            options.SetInterOpNumThreads(1);
            options.SetExecutionMode(ORT_SEQUENTIAL);
            options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_BASIC);

            Ort::Session session{environment, config.model_path.c_str(), options};
            if (session.GetInputCount() != 1 || session.GetOutputCount() != 1) {
                throw std::runtime_error(
                    "policy model must expose exactly one input and one output tensor");
            }

            Ort::AllocatorWithDefaultOptions allocator;
            auto input_name_allocated = session.GetInputNameAllocated(0, allocator);
            auto output_name_allocated = session.GetOutputNameAllocated(0, allocator);
            const std::string input_name{input_name_allocated.get()};
            const std::string output_name{output_name_allocated.get()};
            if (input_name.empty() || output_name.empty()) {
                throw std::runtime_error("policy model has an empty tensor name");
            }

            const auto input_type =
                session.GetInputTypeInfo(0).GetTensorTypeAndShapeInfo();
            const auto output_type =
                session.GetOutputTypeInfo(0).GetTensorTypeAndShapeInfo();
            if (input_type.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT ||
                output_type.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                throw std::runtime_error("policy input and output tensors must use float32");
            }

            const auto model_input_shape = input_type.GetShape();
            const auto model_output_shape = output_type.GetShape();
            const auto is_dimension = [](std::int64_t actual,
                                          std::int64_t expected) {
                return actual < 0 || actual == expected;
            };
            if (model_input_shape.size() != 2 ||
                model_output_shape.size() != 3 ||
                !is_dimension(model_input_shape[0], 1) ||
                !is_dimension(model_input_shape[1],
                              static_cast<std::int64_t>(kNativePolicyFeatureCount)) ||
                !is_dimension(model_output_shape[0], 1) ||
                !is_dimension(model_output_shape[1],
                              static_cast<std::int64_t>(kCombatCellCount)) ||
                !is_dimension(model_output_shape[2], 3)) {
                throw std::runtime_error(
                    "policy tensor shape mismatch: expected input [1,28] and output [1,8,3]");
            }

            ready.store(true, std::memory_order_release);
            set_error({});

            while (!stop.stop_requested()) {
                std::optional<WorkItem> work;
                {
                    std::unique_lock lock(queue_mutex);
                    condition.wait(lock, [&] {
                        return stop.stop_requested() || pending.has_value();
                    });
                    if (stop.stop_requested()) break;
                    work.emplace(std::move(*pending));
                    pending.reset();
                }

                NativePolicyPrediction prediction;
                try {
                    constexpr std::array<std::int64_t, 2> input_shape{1, 28};
                    const auto memory =
                        Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
                    auto input_tensor = Ort::Value::CreateTensor<float>(
                        memory,
                        work->features.data(),
                        work->features.size(),
                        input_shape.data(),
                        input_shape.size());

                    const std::array<const char*, 1> input_names{input_name.c_str()};
                    const std::array<const char*, 1> output_names{output_name.c_str()};
                    std::array<Ort::Value, 1> input_tensors{std::move(input_tensor)};
                    Ort::RunOptions run_options;
                    auto outputs = session.Run(
                        run_options,
                        input_names.data(),
                        input_tensors.data(),
                        input_tensors.size(),
                        output_names.data(),
                        output_names.size());

                    if (outputs.size() != 1 || !outputs[0].IsTensor()) {
                        prediction = failed_prediction(
                            NativePolicyStatus::InvalidOutput,
                            "policy returned no tensor output");
                    } else {
                        const auto output_info = outputs[0].GetTensorTypeAndShapeInfo();
                        if (output_info.GetElementType() !=
                                ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT ||
                            output_info.GetElementCount() != kNativePolicyOutputCount) {
                            prediction = failed_prediction(
                                NativePolicyStatus::InvalidOutput,
                                "policy output must contain exactly 24 float32 logits");
                        } else {
                            const float* logits = outputs[0].GetTensorData<float>();
                            prediction.status = NativePolicyStatus::Ready;
                            for (std::size_t slot = 0; slot < kCombatCellCount; ++slot) {
                                std::size_t selected = 0;
                                float best = -std::numeric_limits<float>::infinity();
                                for (std::size_t action = 0; action < 3; ++action) {
                                    const float score = logits[slot * 3 + action];
                                    if (!std::isfinite(score)) {
                                        prediction = failed_prediction(
                                            NativePolicyStatus::InvalidOutput,
                                            "policy emitted a non-finite action score");
                                        break;
                                    }
                                    if (score > best) {
                                        best = score;
                                        selected = action;
                                    }
                                }
                                if (!prediction.succeeded()) break;
                                prediction.plan[slot] =
                                    static_cast<CombatAction>(selected);
                            }
                        }
                    }
                } catch (const Ort::Exception& exception) {
                    prediction = failed_prediction(
                        NativePolicyStatus::Failed, exception.what());
                } catch (const std::exception& exception) {
                    prediction = failed_prediction(
                        NativePolicyStatus::Failed, exception.what());
                } catch (...) {
                    prediction = failed_prediction(
                        NativePolicyStatus::Failed, "unknown ONNX inference failure");
                }

                try {
                    work->completion.set_value(std::move(prediction));
                } catch (...) {
                    // A caller that timed out may have discarded its future.
                }
                busy.store(false, std::memory_order_release);
            }

            ready.store(false, std::memory_order_release);
        } catch (const Ort::Exception& exception) {
            ready.store(false, std::memory_order_release);
            busy.store(false, std::memory_order_release);
            set_error(exception.what());
        } catch (const std::exception& exception) {
            ready.store(false, std::memory_order_release);
            busy.store(false, std::memory_order_release);
            set_error(exception.what());
        } catch (...) {
            ready.store(false, std::memory_order_release);
            busy.store(false, std::memory_order_release);
            set_error("unknown ONNX model loading failure");
        }
    }
#endif
};

NativePolicyWorker::NativePolicyWorker(NativePolicyConfig config)
    : impl_(std::make_unique<Impl>(std::move(config)))
{
}

NativePolicyWorker::~NativePolicyWorker() = default;

NativePolicyPrediction NativePolicyWorker::predict(
    const NativePolicyObservation& observation)
{
    if (!impl_ || impl_->config.model_path.empty()) {
        return failed_prediction(
            NativePolicyStatus::Disabled, "no local policy model was configured");
    }
    if (!impl_->ready.load(std::memory_order_acquire)) {
        const std::string error = impl_->get_error();
        return failed_prediction(
            error.empty() ? NativePolicyStatus::Loading
                          : NativePolicyStatus::Unavailable,
            error.empty() ? "local policy model is still loading" : error);
    }

#if POTREBY_HAS_ONNXRUNTIME
    std::future<NativePolicyPrediction> future;
    {
        std::lock_guard lock(impl_->queue_mutex);
        if (impl_->busy.load(std::memory_order_acquire) || impl_->pending.has_value()) {
            return failed_prediction(
                NativePolicyStatus::Busy, "previous inference is still running");
        }
        Impl::WorkItem work;
        work.features = make_native_policy_features(observation);
        future = work.completion.get_future();
        impl_->pending.emplace(std::move(work));
        impl_->busy.store(true, std::memory_order_release);
    }
    impl_->condition.notify_one();

    if (future.wait_for(impl_->config.deadline) != std::future_status::ready) {
        return failed_prediction(
            NativePolicyStatus::TimedOut,
            "local policy missed its planning deadline; deterministic fallback selected");
    }
    return future.get();
#else
    (void)observation;
    return failed_prediction(
        NativePolicyStatus::Unavailable, "Potreby was built without ONNX Runtime support");
#endif
}

bool NativePolicyWorker::available() const noexcept
{
    return impl_ && impl_->ready.load(std::memory_order_acquire);
}

bool NativePolicyWorker::enabled() const noexcept
{
    return impl_ && !impl_->config.model_path.empty();
}

std::string NativePolicyWorker::last_error() const
{
    return impl_ ? impl_->get_error() : std::string{"policy worker is unavailable"};
}

} // namespace potreby::ai
