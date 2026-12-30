#include "replay_signature.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <string_view>
#include <vector>
#include <utility>

#ifndef POTREBY_HAS_LIBSODIUM
#define POTREBY_HAS_LIBSODIUM 0
#endif

#if POTREBY_HAS_LIBSODIUM
#include <sodium.h>
#endif

namespace potreby::security {
namespace {

constexpr std::string_view kReplayDomain =
    "POTREBY-REPLAY-SIGNATURE-V1";

std::vector<std::uint8_t> make_signed_message(
    std::span<const std::uint8_t> payload)
{
    std::vector<std::uint8_t> message;
    message.reserve(kReplayDomain.size() + 1u + payload.size());
    message.insert(message.end(), kReplayDomain.begin(), kReplayDomain.end());
    message.push_back(0u);
    message.insert(message.end(), payload.begin(), payload.end());
    return message;
}

ReplayCryptoResult failure(std::string message)
{
    ReplayCryptoResult result;
    result.error = std::move(message);
    return result;
}

} // namespace

bool replay_signatures_available() noexcept
{
#if POTREBY_HAS_LIBSODIUM
    return sodium_init() >= 0;
#else
    return false;
#endif
}

ReplayCryptoResult generate_replay_keypair(ReplayKeyPair& key_pair) noexcept
{
#if POTREBY_HAS_LIBSODIUM
    if (sodium_init() < 0) return failure("libsodium initialisation failed");
    if (crypto_sign_keypair(key_pair.public_key.data(),
                            key_pair.secret_key.data()) != 0) {
        clear_replay_secret_key(key_pair);
        return failure("Ed25519 key generation failed");
    }
    ReplayCryptoResult result;
    result.success = true;
    return result;
#else
    (void)key_pair;
    return failure("Potreby was built without libsodium support");
#endif
}

ReplayCryptoResult sign_replay(
    std::span<const std::uint8_t> payload,
    const ReplayKeyPair& key_pair,
    ReplaySignature& signature) noexcept
{
    if (payload.size() > kMaximumSignedReplayBytes) {
        return failure("replay payload exceeds the 64 MiB signing limit");
    }
#if POTREBY_HAS_LIBSODIUM
    if (sodium_init() < 0) return failure("libsodium initialisation failed");
    try {
        const auto message = make_signed_message(payload);
        if (crypto_sign_detached(
                signature.bytes.data(), nullptr,
                message.data(),
                static_cast<unsigned long long>(message.size()),
                key_pair.secret_key.data()) != 0) {
            return failure("Ed25519 replay signing failed");
        }
        ReplayCryptoResult result;
        result.success = true;
        return result;
    } catch (...) {
        return failure("replay signing could not allocate its bounded message buffer");
    }
#else
    (void)key_pair;
    (void)signature;
    return failure("Potreby was built without libsodium support");
#endif
}

ReplayCryptoResult verify_replay(
    std::span<const std::uint8_t> payload,
    const ReplaySignature& signature,
    std::span<const std::uint8_t, kReplayPublicKeyBytes> trusted_public_key) noexcept
{
    if (payload.size() > kMaximumSignedReplayBytes) {
        return failure("replay payload exceeds the 64 MiB verification limit");
    }
#if POTREBY_HAS_LIBSODIUM
    if (sodium_init() < 0) return failure("libsodium initialisation failed");
    try {
        const auto message = make_signed_message(payload);
        if (crypto_sign_verify_detached(
                signature.bytes.data(),
                message.data(),
                static_cast<unsigned long long>(message.size()),
                trusted_public_key.data()) != 0) {
            return failure("replay signature is invalid or belongs to another trusted key");
        }
        ReplayCryptoResult result;
        result.success = true;
        return result;
    } catch (...) {
        return failure("replay verification could not allocate its bounded message buffer");
    }
#else
    (void)signature;
    (void)trusted_public_key;
    return failure("Potreby was built without libsodium support");
#endif
}

void clear_replay_secret_key(ReplayKeyPair& key_pair) noexcept
{
#if POTREBY_HAS_LIBSODIUM
    sodium_memzero(key_pair.secret_key.data(), key_pair.secret_key.size());
#else
    volatile std::uint8_t* bytes = key_pair.secret_key.data();
    for (std::size_t index = 0; index < key_pair.secret_key.size(); ++index) {
        bytes[index] = 0;
    }
#endif
}

} // namespace potreby::security
