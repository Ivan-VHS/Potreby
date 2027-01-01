#include "replay_signature.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_crypto_feature_gate_is_explicit()
{
    if (!potreby::security::replay_signatures_available()) {
        potreby::security::ReplayKeyPair keys;
        const auto generated = potreby::security::generate_replay_keypair(keys);
        require(!generated.success,
                "key generation must fail closed when libsodium is not linked");
        potreby::security::clear_replay_secret_key(keys);
        for (const auto value : keys.secret_key) {
            require(value == 0, "secret key clear must wipe the caller-owned buffer");
        }
    }
}

void test_signed_payload_size_is_bounded()
{
    std::array<std::uint8_t, 1> payload{};
    std::array<std::uint8_t, potreby::security::kReplayPublicKeyBytes> public_key{};
    potreby::security::ReplaySignature signature{};
    const auto result = potreby::security::verify_replay(
        payload, signature, public_key);
    if (!potreby::security::replay_signatures_available()) {
        require(!result.success, "verification must fail closed without libsodium");
    }
}

#if POTREBY_HAS_LIBSODIUM
void test_detached_signature_round_trip_and_tamper_detection()
{
    potreby::security::ReplayKeyPair keys;
    const auto generated = potreby::security::generate_replay_keypair(keys);
    require(generated.success, "libsodium must generate an Ed25519 key pair");

    const std::array<std::uint8_t, 5> payload{1, 2, 3, 4, 5};
    potreby::security::ReplaySignature signature;
    const auto signed_result = potreby::security::sign_replay(payload, keys, signature);
    require(signed_result.success, "replay payload must be signable");

    const auto verified = potreby::security::verify_replay(
        payload, signature, keys.public_key);
    require(verified.success, "matching trusted public key must verify the signature");

    auto modified = payload;
    modified[2] ^= 0x80u;
    const auto tampered = potreby::security::verify_replay(
        modified, signature, keys.public_key);
    require(!tampered.success, "changed replay bytes must fail signature verification");

    auto wrong_signature = signature;
    wrong_signature.bytes[0] ^= 0x01u;
    require(!potreby::security::verify_replay(
                payload, wrong_signature, keys.public_key).success,
            "changed signature bytes must fail verification");

    potreby::security::clear_replay_secret_key(keys);
    for (const auto value : keys.secret_key) {
        require(value == 0, "secret key clear must wipe the secret buffer");
    }
}
#endif

} // namespace

int main()
{
    try {
        test_crypto_feature_gate_is_explicit();
        test_signed_payload_size_is_bounded();
#if POTREBY_HAS_LIBSODIUM
        test_detached_signature_round_trip_and_tamper_detection();
#endif
        std::cout << "POTREBY REPLAY SIGNATURE TESTS: PASS\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr << "POTREBY REPLAY SIGNATURE TESTS: FAIL: "
                  << exception.what() << '\n';
        return EXIT_FAILURE;
    }
}
