#pragma once

#include "parse.hpp"
#include "types.hpp"
#include <optional>
#include <utility>

namespace stdx {

template <typename... Ts, size_t... Is>
std::expected<details::scan_result<Ts...>, details::scan_error>
parse_all_impl(const std::vector<std::string_view> &input_parts, const std::vector<std::string_view> &format_parts,
               std::index_sequence<Is...>) {
    details::scan_result<Ts...> result;
    std::optional<details::scan_error> error;

    auto try_parse = [&]<typename T, size_t I>() -> bool {
        if (error)
            return false;

        auto parsed = details::parse_value_with_format<T>(input_parts[I], format_parts[I]);
        if (parsed) {
            std::get<I>(result.preparedData) = std::move(*parsed);
            return true;
        } else {
            error = parsed.error();
            return false;
        }
    };

    bool all_success = (try_parse.template operator()<Ts, Is>() && ...);

    if (!all_success) {
        return std::unexpected(*error);
    }

    return result;
}

template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {
    auto sources_result = details::parse_sources<Ts...>(input, format);
    if (!sources_result) {
        return std::unexpected(sources_result.error());
    }

    auto [format_parts, input_parts] = *sources_result;
    if (sizeof...(Ts) != format_parts.size()) {
        return std::unexpected(details::scan_error{"Number of types doesn't match number of placeholders"});
    }

    return parse_all_impl<Ts...>(input_parts, format_parts, std::index_sequence_for<Ts...>{});
}

}  // namespace stdx
