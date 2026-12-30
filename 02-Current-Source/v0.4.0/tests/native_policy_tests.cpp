#include "native_policy.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_feature_vector_has_fixed_shape_and_normalisation()
{
    potreby::ai::NativePolicyObservation observation;
    observation.distance_units = 640;
    observation.own_health_permille = 500;
    observation.opponent_health_permille = 250;
    observation.difficulty = 2;
    observation.observed_opponent_plan.fill(potreby::CombatAction::Guard);
    observation.observed_opponent_plan[0] = potreby::CombatAction::Hand;
    observation.observed_opponent_plan[1] = potreby::CombatAction::Foot;

    const auto features = potreby::ai::make_native_policy_features(observation);
    require(features.size() == 28, "model input must contain 28 float features");
    require(std::abs(features[0] - 0.5F) < 0.0001F, "distance must be normalised");
    require(std::abs(features[1] - 0.5F) < 0.0001F, "own health must be normalised");
    require(std::abs(features[2] - 0.25F) < 0.0001F, "opponent health must be normalised");
    require(std::abs(features[3] - 1.0F) < 0.0001F, "difficulty must be normalised");
    require(features[4] == 1.0F, "Hand must map to the first one-hot action slot");
    require(features[8] == 1.0F, "Foot must map to the second one-hot action slot");
    require(features[12] == 1.0F, "Guard must map to the third one-hot action slot");
}

void test_observation_clamps_out_of_range_values()
{
    potreby::ai::NativePolicyObservation observation;
    observation.distance_units = -20;
    observation.own_health_permille = 5000;
    observation.opponent_health_permille = -1;
    observation.difficulty = 99;
    const auto features = potreby::ai::make_native_policy_features(observation);
    require(features[0] == 0.0F, "negative distance must clamp to zero");
    require(features[1] == 1.0F, "health above 1000 must clamp to one");
    require(features[2] == 0.0F, "negative health must clamp to zero");
    require(features[3] == 1.0F, "difficulty above range must clamp to one");
}

void test_missing_model_uses_disabled_status_without_blocking()
{
    potreby::ai::NativePolicyConfig config;
    config.model_path.clear();
    potreby::ai::NativePolicyWorker worker{config};
    const auto prediction = worker.predict({});
    require(prediction.status == potreby::ai::NativePolicyStatus::Disabled,
            "missing model must produce a safe disabled status");
    require(!prediction.succeeded(), "disabled inference must not produce an action plan");
}

} // namespace

int main()
{
    try {
        test_feature_vector_has_fixed_shape_and_normalisation();
        test_observation_clamps_out_of_range_values();
        test_missing_model_uses_disabled_status_without_blocking();
        std::cout << "POTREBY NATIVE POLICY TESTS: PASS\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr << "POTREBY NATIVE POLICY TESTS: FAIL: "
                  << exception.what() << '\n';
        return EXIT_FAILURE;
    }
}
