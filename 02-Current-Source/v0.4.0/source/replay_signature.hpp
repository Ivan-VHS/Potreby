#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace potreby::security {

inline constexpr std::size_t kReplayPublicKeyBytes = 32;
inline constexpr std::size_t kReplaySecretKeyBytes = 64;
inline constexpr std::size_t kReplaySignatureBytes = 64;
inline constexpr std::size_t kMaximumSignedReplayBytes = 64u * 1024u * 1024u;

struct ReplayKeyPair {
    std::array<std::uint8_t, kReplayPublicKeyBytes> public_key{};
    std::array<std::uint8_t, kReplaySecretKeyBytes> secret_key{};
};

struct ReplaySignature {
    std::array<std::uint8_t, kReplaySignatureBytes> bytes{};
};

struct ReplayCryptoResult {
    bool success = false;
    std::string error;
};

[[nodiscard]] bool replay_signatures_available() noexcept;

// The caller owns and protects the secret key. This function never persists it.
[[nodiscard]] ReplayCryptoResult generate_replay_keypair(
    ReplayKeyPair& key_pair) noexcept;

// Signs the versioned Potreby replay domain plus the exact payload bytes.
// The matching public key must be stored in a trusted location by the caller.
[[nodiscard]] ReplayCryptoResult sign_replay(
    std::span<const std::uint8_t> payload,
    const ReplayKeyPair& key_pair,
    ReplaySignature& signature) noexcept;

// Verification requires a separately trusted public key. A key bundled beside
// an untrusted replay file is not, by itself, an authenticity guarantee.
[[nodiscard]] ReplayCryptoResult verify_replay(
    std::span<const std::uint8_t> payload,
    const ReplaySignature& signature,
    std::span<const std::uint8_t, kReplayPublicKeyBytes> trusted_public_key) noexcept;

void clear_replay_secret_key(ReplayKeyPair& key_pair) noexcept;

} // namespace potreby::security
