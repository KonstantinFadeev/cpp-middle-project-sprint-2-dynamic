#include <gtest/gtest.h>
#include <print>

#include "scan.hpp"

TEST(ScanTest, SimpleTest) {
    auto result = stdx::scan<std::string>("number", "{}");
    ASSERT_FALSE(result);
}

TEST(ScanTest, SingleInteger) {
    auto result = stdx::scan<int32_t>("42", "{%d}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), 42);
}

TEST(ScanTest, MultipleTypes) {
    auto result = stdx::scan<int32_t, double, std::string>("42 3.14 hello", "{%d} {%f} {%s}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), 42);
    EXPECT_DOUBLE_EQ(std::get<1>(result->values()), 3.14);
    EXPECT_EQ(std::get<2>(result->values()), "hello");
}

TEST(ScanTest, WithUnformattedText) {
    auto result =
        stdx::scan<int32_t, double>("I want to sum 42 and 3.14 numbers.", "I want to sum {%d} and {%f} numbers.");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), 42);
    EXPECT_DOUBLE_EQ(std::get<1>(result->values()), 3.14);
}

TEST(ScanTest, WithFormatSpecifiers) {
    auto result = stdx::scan<int32_t, uint32_t, float, std::string>("-42 100 3.14 test", "{%d} {%u} {%f} {%s}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), -42);
    EXPECT_EQ(std::get<1>(result->values()), 100);
    EXPECT_FLOAT_EQ(std::get<2>(result->values()), 3.14f);
    EXPECT_EQ(std::get<3>(result->values()), "test");
}

TEST(ScanTest, DifferentIntegerTypes) {
    auto result = stdx::scan<int8_t, int16_t, int32_t, int64_t>("10 1000 100000 10000000000", "{%d} {%d} {%d} {%d}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), 10);
    EXPECT_EQ(std::get<1>(result->values()), 1000);
    EXPECT_EQ(std::get<2>(result->values()), 100000);
    EXPECT_EQ(std::get<3>(result->values()), 10000000000LL);
}

TEST(ScanTest, UnsignedTypes) {
    auto result =
        stdx::scan<uint8_t, uint16_t, uint32_t, uint64_t>("10 1000 100000 10000000000", "{%u} {%u} {%u} {%u}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), 10);
    EXPECT_EQ(std::get<1>(result->values()), 1000);
    EXPECT_EQ(std::get<2>(result->values()), 100000);
    EXPECT_EQ(std::get<3>(result->values()), 10000000000ULL);
}

TEST(ScanTest, FloatingPointTypes) {
    auto result = stdx::scan<float, double>("3.14 2.718281828", "{%f} {%f}");
    ASSERT_TRUE(result);
    EXPECT_FLOAT_EQ(std::get<0>(result->values()), 3.14f);
    EXPECT_DOUBLE_EQ(std::get<1>(result->values()), 2.718281828);
}

TEST(ScanTest, StringView) {
    auto result = stdx::scan<std::string_view>("hello", "{%s}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), "hello");
}

TEST(ScanTest, NegativeNumbers) {
    auto result = stdx::scan<int32_t, double>("-42 -3.14", "{%d} {%f}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), -42);
    EXPECT_DOUBLE_EQ(std::get<1>(result->values()), -3.14);
}

TEST(ScanTest, SpecifiersWithoutPercent) {
    auto result = stdx::scan<int32_t, uint32_t, float, std::string>("-42 100 3.14 test", "{d} {u} {f} {s}");
    ASSERT_TRUE(result);
    EXPECT_EQ(std::get<0>(result->values()), -42);
    EXPECT_EQ(std::get<1>(result->values()), 100);
    EXPECT_FLOAT_EQ(std::get<2>(result->values()), 3.14f);
    EXPECT_EQ(std::get<3>(result->values()), "test");
}

TEST(ScanTest, TooManyTypes) {
    auto result = stdx::scan<int32_t, int32_t>("42", "{%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Number of types"), std::string::npos);
}

TEST(ScanTest, TooManyPlaceholders) {
    auto result = stdx::scan<int32_t>("42 100", "{%d} {%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Number of types"), std::string::npos);
}

TEST(ScanTest, WrongSpecifierForFloat) {
    auto result = stdx::scan<float>("3.14", "{%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("signed integer"), std::string::npos);
}

TEST(ScanTest, WrongSpecifierForInt) {
    auto result = stdx::scan<int32_t>("42", "{%f}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("floating point"), std::string::npos);
}

TEST(ScanTest, WrongSpecifierForSigned) {
    auto result = stdx::scan<int32_t>("42", "{%u}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("unsigned integer"), std::string::npos);
}

TEST(ScanTest, WrongSpecifierForUnsigned) {
    auto result = stdx::scan<uint32_t>("42", "{%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("signed integer"), std::string::npos);
}

TEST(ScanTest, InvalidNumberFormat) {
    auto result = stdx::scan<int32_t>("abc", "{%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Failed to parse"), std::string::npos);
}

TEST(ScanTest, ExtraCharactersAfterNumber) {
    auto result = stdx::scan<int32_t>("42abc", "{%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Extra characters"), std::string::npos);
}

TEST(ScanTest, UnformattedTextMismatch) {
    auto result = stdx::scan<int32_t>("Value: 42", "Number: {%d}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Unformatted text"), std::string::npos);
}

TEST(ScanTest, UnknownFormatSpecifier) {
    auto result = stdx::scan<int32_t>("42", "{%x}");
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().message.find("Unknown format specifier"), std::string::npos);
}