#include "ai_assistant.hpp"
#include "ai_assistant_internal.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void test_responses_api_text_is_extracted()
{
    const std::string body = R"json({
        "id":"resp_test",
        "output":[
            {"type":"message","content":[
                {"type":"output_text","text":"Round analysis"},
                {"type":"output_text","text":"Keep the guard route."}
            ]}
        ]
    })json";

    const std::string text = potreby::ai::detail::extract_response_text(
        body, potreby::ai::ApiProtocol::Responses);
    require(text == "Round analysis\nKeep the guard route.",
            "Responses API output text must be joined in order");
}

void test_responses_api_output_text_shortcut_is_supported()
{
    const std::string body =
        R"json({"output_text":"A concise training note."})json";
    require(potreby::ai::detail::extract_response_text(
                body, potreby::ai::ApiProtocol::Responses) ==
                "A concise training note.",
            "The output_text convenience field must be supported");
}

void test_chat_completions_string_content_is_extracted()
{
    const std::string body = R"json({
        "choices":[{"message":{"role":"assistant","content":"Review the replay."}}]
    })json";
    require(potreby::ai::detail::extract_response_text(
                body, potreby::ai::ApiProtocol::ChatCompletions) ==
                "Review the replay.",
            "Chat Completions string content must be supported");
}

void test_chat_completions_segmented_content_is_extracted()
{
    const std::string body = R"json({
        "choices":[{"message":{"content":[
            {"type":"text","text":"First point."},
            {"type":"text","text":"Second point."}
        ]}}]
    })json";
    require(potreby::ai::detail::extract_response_text(
                body, potreby::ai::ApiProtocol::ChatCompletions) ==
                "First point.\nSecond point.",
            "Chat Completions segmented content must be joined");
}

void test_invalid_json_and_tool_only_response_return_empty_text()
{
    require(potreby::ai::detail::extract_response_text(
                "{not-json", potreby::ai::ApiProtocol::Responses).empty(),
            "Invalid JSON must not produce response text");
    require(potreby::ai::detail::extract_response_text(
                R"json({"choices":[{"message":{"tool_calls":[]}}]})json",
                potreby::ai::ApiProtocol::ChatCompletions).empty(),
            "Tool-only content must not be mistaken for assistant text");
}

void test_http_error_message_is_extracted()
{
    require(potreby::ai::detail::extract_error_message(
                R"json({"error":{"message":"Model unavailable"}})json") ==
                "Model unavailable",
            "Structured API errors must preserve the service message");
}

void test_only_numeric_loopback_http_is_allowed()
{
    using potreby::ai::detail::is_valid_base_url;
    require(is_valid_base_url("http://127.0.0.1:8765/v1"),
            "IPv4 loopback host must be accepted");
    require(is_valid_base_url("http://[::1]:8765/v1"),
            "IPv6 loopback host must be accepted");
    require(is_valid_base_url("http://127.0.0.1/v1"),
            "IPv4 loopback without an explicit port must be accepted");
    require(!is_valid_base_url("https://api.openai.com/v1"),
            "Remote HTTPS endpoints must be rejected");
    require(!is_valid_base_url("http://localhost:8765/v1"),
            "Hostnames requiring DNS resolution must be rejected");
    require(!is_valid_base_url("http://example.com/v1"),
            "Remote HTTP endpoints must be rejected");
    require(!is_valid_base_url("http://127.0.0.1.evil/v1"),
            "Lookalike loopback hostnames must be rejected");
    require(!is_valid_base_url("http://127.0.0.1:65536/v1"),
            "Out-of-range local ports must be rejected");
    require(!is_valid_base_url("http://127.0.0.1/v1?redirect=1"),
            "Query parameters must be rejected");
}

void test_client_rejects_missing_model_and_bad_limits()
{
    bool missing_model_rejected = false;
    try {
        potreby::ai::ClientConfig config;
        config.base_url = "http://127.0.0.1:8765/v1";
        config.model.clear();
        (void)potreby::ai::Client{config};
    } catch (const std::invalid_argument&) {
        missing_model_rejected = true;
    }
    require(missing_model_rejected, "A missing model id must be rejected");

    bool unsafe_limit_rejected = false;
    try {
        potreby::ai::ClientConfig config;
        config.base_url = "https://api.openai.com/v1";
        config.model = "test-model";
        config.max_response_bytes = 64u * 1024u * 1024u;
        (void)potreby::ai::Client{config};
    } catch (const std::invalid_argument&) {
        unsafe_limit_rejected = true;
    }
    require(unsafe_limit_rejected, "Oversized response limits must be rejected");
}

void test_empty_prompt_fails_without_network_access()
{
    potreby::ai::ClientConfig config;
    config.base_url = "https://api.openai.com/v1";
    config.model = "test-model";

    const potreby::ai::Client client{config};
    const auto result = client.generate({});
    require(!result.success && result.error == "AI prompt is empty",
            "An empty prompt must fail before starting local inference");
}

} // namespace

int main()
{
    try {
        test_responses_api_text_is_extracted();
        test_responses_api_output_text_shortcut_is_supported();
        test_chat_completions_string_content_is_extracted();
        test_chat_completions_segmented_content_is_extracted();
        test_invalid_json_and_tool_only_response_return_empty_text();
        test_http_error_message_is_extracted();
        test_only_numeric_loopback_http_is_allowed();
        test_client_rejects_missing_model_and_bad_limits();
        test_empty_prompt_fails_without_network_access();
        std::cout << "Potreby AI assistant tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Potreby AI assistant test failed: " << error.what() << '\n';
        return 1;
    }
}
