#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace potreby::ai {

enum class ApiProtocol : std::uint8_t {
    Responses,
    ChatCompletions
};

struct ClientConfig {
    std::string base_url;
    std::string model;
    ApiProtocol protocol = ApiProtocol::ChatCompletions;
    std::chrono::milliseconds connect_timeout{5000};
    std::chrono::milliseconds request_timeout{30000};
    std::size_t max_prompt_bytes = 32u * 1024u;
    std::size_t max_response_bytes = 1024u * 1024u;
    std::uint32_t max_output_tokens = 768;

    [[nodiscard]] static ClientConfig local_from_environment();
    [[deprecated("Use local_from_environment(); only numeric loopback AI hosts are supported.")]]
    [[nodiscard]] static ClientConfig openai_from_environment();
    [[deprecated("Use local_from_environment(); only numeric loopback AI hosts are supported.")]]
    [[nodiscard]] static ClientConfig nvidia_nim_from_environment();
};

struct Prompt {
    std::string system_instruction;
    std::string user_input;
};

struct Completion {
    bool success = false;
    long http_status = 0;
    std::string text;
    std::string error;
};

class Client {
public:
    explicit Client(ClientConfig config);

    [[nodiscard]] Completion generate(const Prompt& prompt) const noexcept;
    [[nodiscard]] const ClientConfig& config() const noexcept;

private:
    ClientConfig config_;
};

} // namespace potreby::ai
