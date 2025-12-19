#pragma once

#include <charconv>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

template <typename T>
using remove_cv_t = std::remove_cv_t<T>;

template <typename T>
consteval bool is_signed_integer() {
    using BaseT = remove_cv_t<T>;
    return std::is_same_v<BaseT, int8_t> || std::is_same_v<BaseT, int16_t> || std::is_same_v<BaseT, int32_t> ||
           std::is_same_v<BaseT, int64_t>;
}

template <typename T>
consteval bool is_unsigned_integer() {
    using BaseT = remove_cv_t<T>;
    return std::is_same_v<BaseT, uint8_t> || std::is_same_v<BaseT, uint16_t> || std::is_same_v<BaseT, uint32_t> ||
           std::is_same_v<BaseT, uint64_t>;
}

template <typename T>
consteval bool is_floating_point() {
    using BaseT = remove_cv_t<T>;
    return std::is_same_v<BaseT, float> || std::is_same_v<BaseT, double>;
}

template <typename T>
consteval bool is_string_type() {
    using BaseT = remove_cv_t<T>;
    return std::is_same_v<BaseT, std::string> || std::is_same_v<BaseT, std::string_view>;
}

template <typename T>
std::expected<T, scan_error> parse_value(std::string_view input) {
    using BaseT = remove_cv_t<T>;

    if constexpr (is_signed_integer<T>() || is_unsigned_integer<T>()) {
        BaseT value;
        auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), value);
        if (ec != std::errc{}) {
            return std::unexpected(scan_error{"Failed to parse integer value"});
        }
        if (ptr != input.data() + input.size()) {
            return std::unexpected(scan_error{"Extra characters after integer value"});
        }
        return static_cast<T>(value);
    } else if constexpr (is_floating_point<T>()) {
        BaseT value;
        auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), value);
        if (ec != std::errc{}) {
            return std::unexpected(scan_error{"Failed to parse floating point value"});
        }
        if (ptr != input.data() + input.size()) {
            return std::unexpected(scan_error{"Extra characters after floating point value"});
        }
        return static_cast<T>(value);
    } else if constexpr (is_string_type<T>()) {
        if constexpr (std::is_same_v<BaseT, std::string>) {
            return std::string(input);
        } else {
            return input;
        }
    } else {
        return std::unexpected(scan_error{"Unsupported type for scanning"});
    }
}

template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    if (fmt.empty()) {
        return std::unexpected(scan_error{"Empty format specifier"});
    } else if (fmt == "%d" || fmt == "d") {
        if (!is_signed_integer<T>()) {
            return std::unexpected(scan_error{"Specifier 'd' requires signed integer type"});
        }
    } else if (fmt == "%u" || fmt == "u") {
        if (!is_unsigned_integer<T>()) {
            return std::unexpected(scan_error{"Specifier 'u' requires unsigned integer type"});
        }
    } else if (fmt == "%f" || fmt == "f") {
        if (!is_floating_point<T>()) {
            return std::unexpected(scan_error{"Specifier 'f' requires floating point type"});
        }
    } else if (fmt == "%s" || fmt == "s") {
        if (!is_string_type<T>()) {
            return std::unexpected(scan_error{"Specifier 's' requires string type"});
        }
    } else {
        return std::unexpected(scan_error{"Unknown format specifier"});
    }

    return parse_value<T>(input);
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

}  // namespace stdx::details