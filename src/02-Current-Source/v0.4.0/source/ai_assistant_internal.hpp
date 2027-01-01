#pragma once

#include "ai_assistant.hpp"

#include <string>
#include <string_view>

namespace potreby::ai::detail {

[[nodiscard]] bool is_valid_base_url(std::string_view url) noexcept;
[[nodiscard]] std::string extract_response_text(
    std::string_view response_body,
    ApiProtocol protocol);
[[nodiscard]] std::string extract_error_message(
    std::string_view response_body);

} // namespace potreby::ai::detail
