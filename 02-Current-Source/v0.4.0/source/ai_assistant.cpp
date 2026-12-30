#include "ai_assistant.hpp"
#include "ai_assistant_internal.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace potreby::ai {
namespace {

using Json = nlohmann::json;

std::string read_environment(const char* name)
{
    if (name == nullptr || *name == '\0') {
        return {};
    }
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

std::string trim_trailing_slashes(std::string value)
{
    while (!value.empty() && value.back() == '/') {
        value.pop_back();
    }
    return value;
}

bool initialise_curl() noexcept
{
    static std::once_flag once;
    static CURLcode result = CURLE_FAILED_INIT;
    std::call_once(once, [] {
        result = curl_global_init(CURL_GLOBAL_DEFAULT);
    });
    return result == CURLE_OK;
}

struct ResponseBuffer {
    std::string body;
    std::size_t limit = 0;
    bool exceeded_limit = false;
};

std::size_t receive_body(char* data, std::size_t unit_size,
                         std::size_t unit_count, void* user_data) noexcept
{
    if (user_data == nullptr || data == nullptr) {
        return 0;
    }

    auto& buffer = *static_cast<ResponseBuffer*>(user_data);
    if (unit_size != 0 &&
        unit_count > std::numeric_limits<std::size_t>::max() / unit_size) {
        buffer.exceeded_limit = true;
        return 0;
    }

    const std::size_t bytes = unit_size * unit_count;
    if (bytes > buffer.limit || buffer.body.size() > buffer.limit - bytes) {
        buffer.exceeded_limit = true;
        return 0;
    }

    try {
        buffer.body.append(data, bytes);
        return bytes;
    } catch (...) {
        return 0;
    }
}

Json make_payload(const ClientConfig& config, const Prompt& prompt)
{
    if (config.protocol == ApiProtocol::Responses) {
        Json payload{
            {"model", config.model},
            {"input", prompt.user_input},
            {"max_output_tokens", config.max_output_tokens},
            {"store", false},
            {"stream", false}
        };
        if (!prompt.system_instruction.empty()) {
            payload["instructions"] = prompt.system_instruction;
        }
        return payload;
    }

    Json messages = Json::array();
    if (!prompt.system_instruction.empty()) {
        messages.push_back({
            {"role", "system"},
            {"content", prompt.system_instruction}
        });
    }
    messages.push_back({
        {"role", "user"},
        {"content", prompt.user_input}
    });

    return Json{
        {"model", config.model},
        {"messages", std::move(messages)},
        {"max_tokens", config.max_output_tokens},
        {"temperature", 0.2},
        {"stream", false}
    };
}

std::string endpoint_url(const ClientConfig& config)
{
    const std::string suffix = config.protocol == ApiProtocol::Responses
        ? "/responses"
        : "/chat/completions";
    return trim_trailing_slashes(config.base_url) + suffix;
}

Completion failure(std::string message, long status = 0)
{
    Completion result;
    result.http_status = status;
    result.error = std::move(message);
    return result;
}

} // namespace

ClientConfig ClientConfig::openai_from_environment()
{
    ClientConfig config;
    config.base_url = "https://api.openai.com/v1";
    config.model = read_environment("OPENAI_MODEL");
    config.api_key_environment_variable = "OPENAI_API_KEY";
    config.protocol = ApiProtocol::Responses;
    config.require_api_key = true;
    return config;
}

ClientConfig ClientConfig::nvidia_nim_from_environment()
{
    ClientConfig config;
    const std::string endpoint = read_environment("POTREBY_NIM_BASE_URL");
    config.base_url = endpoint.empty()
        ? "http://127.0.0.1:8000/v1"
        : endpoint;
    config.model = read_environment("POTREBY_NIM_MODEL");
    config.api_key_environment_variable = "NVIDIA_NIM_API_KEY";
    config.protocol = ApiProtocol::Responses;
    config.require_api_key = false;
    return config;
}

Client::Client(ClientConfig config)
    : config_(std::move(config))
{
    config_.base_url = trim_trailing_slashes(std::move(config_.base_url));

    if (!detail::is_valid_base_url(config_.base_url)) {
        throw std::invalid_argument(
            "AI base URL must use HTTPS, or HTTP on the local loopback interface");
    }
    if (config_.model.empty()) {
        throw std::invalid_argument("AI model name must not be empty");
    }
    if (config_.connect_timeout.count() <= 0 ||
        config_.request_timeout.count() <= 0 ||
        config_.connect_timeout > config_.request_timeout ||
        config_.connect_timeout > std::chrono::milliseconds{30000} ||
        config_.request_timeout > std::chrono::milliseconds{300000}) {
        throw std::invalid_argument("AI request timeouts are invalid");
    }
    if (config_.max_prompt_bytes == 0 ||
        config_.max_response_bytes == 0 ||
        config_.max_output_tokens == 0) {
        throw std::invalid_argument("AI request limits must be positive");
    }
    if (config_.max_prompt_bytes > 1024u * 1024u ||
        config_.max_response_bytes > 16u * 1024u * 1024u ||
        config_.max_output_tokens > 32768u) {
        throw std::invalid_argument("AI request limits exceed the supported safety bounds");
    }
}

Completion Client::generate(const Prompt& prompt) const noexcept
{
    try {
        if (prompt.user_input.empty()) {
            return failure("AI prompt is empty");
        }
        if (prompt.user_input.size() > config_.max_prompt_bytes ||
            prompt.system_instruction.size() > config_.max_prompt_bytes) {
            return failure("AI prompt exceeds the configured size limit");
        }

        const std::string api_key =
            read_environment(config_.api_key_environment_variable.c_str());
        if (config_.require_api_key && api_key.empty()) {
            return failure(
                "The configured API key environment variable is not set");
        }

        if (!initialise_curl()) {
            return failure("The HTTP transport could not be initialised");
        }

        const Json payload = make_payload(config_, prompt);
        const std::string request_body = payload.dump();

        std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle(
            curl_easy_init(), &curl_easy_cleanup);
        if (!handle) {
            return failure("The HTTP request handle could not be created");
        }

        ResponseBuffer response;
        response.limit = config_.max_response_bytes;
        std::array<char, CURL_ERROR_SIZE> transport_error{};

        curl_slist* raw_headers = curl_slist_append(
            nullptr, "Content-Type: application/json");
        if (raw_headers == nullptr) {
            return failure("The HTTP headers could not be allocated");
        }
        curl_slist* accepted_headers = curl_slist_append(
            raw_headers, "Accept: application/json");
        if (accepted_headers == nullptr) {
            curl_slist_free_all(raw_headers);
            return failure("The HTTP headers could not be allocated");
        }
        std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
            accepted_headers, &curl_slist_free_all);

        if (!api_key.empty()) {
            const std::string authorization = "Authorization: Bearer " + api_key;
            curl_slist* appended = curl_slist_append(headers.get(), authorization.c_str());
            if (appended == nullptr) {
                return failure("The authorization header could not be allocated");
            }
            headers.release();
            headers.reset(appended);
        }

        const std::string url = endpoint_url(config_);
        curl_easy_setopt(handle.get(), CURLOPT_URL, url.c_str());
        curl_easy_setopt(handle.get(), CURLOPT_HTTPHEADER, headers.get());
        curl_easy_setopt(handle.get(), CURLOPT_POST, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_POSTFIELDS, request_body.data());
        curl_easy_setopt(handle.get(), CURLOPT_POSTFIELDSIZE_LARGE,
                         static_cast<curl_off_t>(request_body.size()));
        curl_easy_setopt(handle.get(), CURLOPT_WRITEFUNCTION, &receive_body);
        curl_easy_setopt(handle.get(), CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(handle.get(), CURLOPT_ERRORBUFFER, transport_error.data());
        curl_easy_setopt(handle.get(), CURLOPT_CONNECTTIMEOUT_MS,
                         static_cast<long>(config_.connect_timeout.count()));
        curl_easy_setopt(handle.get(), CURLOPT_TIMEOUT_MS,
                         static_cast<long>(config_.request_timeout.count()));
        curl_easy_setopt(handle.get(), CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(handle.get(), CURLOPT_MAXREDIRS, 0L);
        curl_easy_setopt(handle.get(), CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(handle.get(), CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(handle.get(), CURLOPT_ACCEPT_ENCODING, "");
        curl_easy_setopt(handle.get(), CURLOPT_USERAGENT, "Potreby-Native-AI/1.0");

        const CURLcode transfer = curl_easy_perform(handle.get());
        if (response.exceeded_limit) {
            return failure("AI response exceeded the configured size limit");
        }
        if (transfer != CURLE_OK) {
            return failure("AI request failed: " +
                std::string{transport_error[0] != '\0'
                    ? transport_error.data()
                    : curl_easy_strerror(transfer)});
        }

        long http_status = 0;
        curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &http_status);
        if (http_status < 200 || http_status >= 300) {
            std::string message = detail::extract_error_message(response.body);
            if (message.empty()) {
                message = "AI service returned a non-success HTTP status";
            }
            return failure(std::move(message), http_status);
        }

        std::string text = detail::extract_response_text(
            response.body, config_.protocol);
        if (text.empty()) {
            return failure("AI service returned no text content", http_status);
        }

        Completion result;
        result.success = true;
        result.http_status = http_status;
        result.text = std::move(text);
        return result;
    } catch (const std::exception& exception) {
        return failure(std::string{"AI request could not be completed: "} +
                       exception.what());
    } catch (...) {
        return failure("AI request could not be completed because of an unknown error");
    }
}

const ClientConfig& Client::config() const noexcept
{
    return config_;
}

namespace detail {

bool is_valid_base_url(std::string_view url) noexcept
{
    if (url.empty() || url.find_first_of(" \t\r\n?#") != std::string_view::npos) {
        return false;
    }

    if (url.starts_with("https://")) {
        const std::string_view authority_and_path = url.substr(8);
        const std::size_t path_position = authority_and_path.find('/');
        const std::string_view authority =
            authority_and_path.substr(0, path_position);
        return !authority.empty() && authority.find('@') == std::string_view::npos;
    }

    if (!url.starts_with("http://")) {
        return false;
    }

    const std::string_view authority_and_path = url.substr(7);
    const std::size_t path_position = authority_and_path.find('/');
    const std::string_view host_port =
        authority_and_path.substr(0, path_position);
    if (host_port.find('@') != std::string_view::npos) {
        return false;
    }
    return host_port.starts_with("127.0.0.1:") ||
           host_port == "127.0.0.1" ||
           host_port.starts_with("localhost:") ||
           host_port == "localhost" ||
           host_port.starts_with("[::1]:") ||
           host_port == "[::1]";
}

std::string extract_response_text(std::string_view response_body,
                                  ApiProtocol protocol)
{
    const Json root = Json::parse(response_body, nullptr, false);
    if (root.is_discarded() || !root.is_object()) {
        return {};
    }

    if (protocol == ApiProtocol::Responses) {
        if (root.contains("output_text") && root["output_text"].is_string()) {
            return root["output_text"].get<std::string>();
        }

        std::string combined;
        const auto output = root.find("output");
        if (output == root.end() || !output->is_array()) {
            return {};
        }

        for (const auto& item : *output) {
            const auto content = item.find("content");
            if (content == item.end() || !content->is_array()) {
                continue;
            }
            for (const auto& part : *content) {
                const auto type = part.find("type");
                const auto text = part.find("text");
                if (text != part.end() && text->is_string() &&
                    (type == part.end() || !type->is_string() ||
                     type->get<std::string>() == "output_text" ||
                     type->get<std::string>() == "text")) {
                    if (!combined.empty()) {
                        combined.push_back('\n');
                    }
                    combined += text->get<std::string>();
                }
            }
        }
        return combined;
    }

    const auto choices = root.find("choices");
    if (choices == root.end() || !choices->is_array() || choices->empty()) {
        return {};
    }
    const auto message = choices->front().find("message");
    if (message == choices->front().end() || !message->is_object()) {
        return {};
    }
    const auto content = message->find("content");
    if (content == message->end()) {
        return {};
    }
    if (content->is_string()) {
        return content->get<std::string>();
    }
    if (content->is_array()) {
        std::string combined;
        for (const auto& part : *content) {
            const auto text = part.find("text");
            if (text != part.end() && text->is_string()) {
                if (!combined.empty()) {
                    combined.push_back('\n');
                }
                combined += text->get<std::string>();
            }
        }
        return combined;
    }
    return {};
}

std::string extract_error_message(std::string_view response_body)
{
    const Json root = Json::parse(response_body, nullptr, false);
    if (root.is_discarded() || !root.is_object()) {
        return {};
    }
    const auto error = root.find("error");
    if (error == root.end()) {
        return {};
    }
    if (error->is_string()) {
        return error->get<std::string>();
    }
    if (error->is_object()) {
        const auto message = error->find("message");
        if (message != error->end() && message->is_string()) {
            return message->get<std::string>();
        }
    }
    return {};
}

} // namespace detail
} // namespace potreby::ai
