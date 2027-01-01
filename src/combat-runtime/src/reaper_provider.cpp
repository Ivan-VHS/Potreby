#include "potreby/reaper_provider.h"
#include "potreby/combat_runtime.hpp"

#include <cstdint>
#include <limits>

uint32_t potreby_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == POTREBY_REAPER_PROVIDER_ABI_VERSION ? UINT32_C(1) : UINT32_C(0);
}

int32_t potreby_reaper_move_valid_v1(uint32_t move_id) {
    if (move_id == 1U) {
        return potreby::combat::validate_move(potreby::combat::make_light_move()) ? 1 : 0;
    }
    if (move_id == 2U) {
        return potreby::combat::validate_move(potreby::combat::make_heavy_move()) ? 1 : 0;
    }
    return -1;
}

uint32_t potreby_reaper_tick_rate_v1(void) {
    return potreby::combat::kSimulationRateHz;
}

uint64_t potreby_reaper_state_hash_after_v1(
    uint32_t player_one_action,
    uint32_t player_two_action,
    uint32_t steps
) {
    constexpr uint32_t kMaximumSteps = 100000U;
    if (player_one_action > static_cast<uint32_t>(potreby::combat::Action::HeavyAttack) ||
        player_two_action > static_cast<uint32_t>(potreby::combat::Action::HeavyAttack) ||
        steps > kMaximumSteps) {
        return std::numeric_limits<uint64_t>::max();
    }

    potreby::combat::CombatRuntime runtime;
    const auto first = static_cast<potreby::combat::Action>(player_one_action);
    const auto second = static_cast<potreby::combat::Action>(player_two_action);
    for (uint32_t index = 0U; index < steps; ++index) {
        runtime.step(first, second);
    }
    return runtime.state_hash();
}


#include "reaper/provider_sdk_v1.h"

static ReaperTypedStatus potreby_state_hash_handler(
    void *, const ReaperTypedValue *arguments, size_t count, ReaperTypedValue *result
) {
    if (arguments == nullptr || result == nullptr || count != 3U ||
        arguments[0].kind != REAPER_TYPED_U64 ||
        arguments[1].kind != REAPER_TYPED_U64 ||
        arguments[2].kind != REAPER_TYPED_U64 ||
        arguments[0].as.u64 > UINT32_MAX ||
        arguments[1].as.u64 > UINT32_MAX ||
        arguments[2].as.u64 > UINT32_MAX)
        return REAPER_TYPED_INVALID_ARGUMENT;
    const uint64_t hash = potreby_reaper_state_hash_after_v1(
        static_cast<uint32_t>(arguments[0].as.u64),
        static_cast<uint32_t>(arguments[1].as.u64),
        static_cast<uint32_t>(arguments[2].as.u64));
    if (hash == std::numeric_limits<uint64_t>::max()) return REAPER_TYPED_HANDLER_ERROR;
    result->kind = REAPER_TYPED_U64;
    result->flags = 0U;
    result->as.u64 = hash;
    return REAPER_TYPED_OK;
}

extern "C" int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec args[] = {
        {.kind = REAPER_TYPED_U64}, {.kind = REAPER_TYPED_U64}, {.kind = REAPER_TYPED_U64}
    };
    static const ReaperTypedOperationSpec operation = {
        .domain = "combat", .name = "state_hash_after",
        .abi_major = 1U, .abi_minor = 0U, .required_capabilities = 0U,
        .arguments = args, .argument_count = 3U,
        .result = {.kind = REAPER_TYPED_U64},
        .handler = potreby_state_hash_handler, .context = nullptr
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = static_cast<uint32_t>(sizeof(ReaperProviderExportV1)),
        .contract_suffix = "combat.state_hash_after",
        .domain = "combat", .name = "state_hash_after",
        .abi_major = 1U, .abi_minor = 0U, .effects = 0U,
        .operation = &operation
    };
    if (host == nullptr || host->struct_size < sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == nullptr || host->register_export == nullptr)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
