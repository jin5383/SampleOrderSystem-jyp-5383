#pragma once

// Minimal self-registering, assert-based unit test framework for
// SampleOrderSystem's Model-layer domain logic (수율/실생산량/FIFO 생산
// 큐/상태 전이). CLAUDE.md 2장 bans introducing new external dependencies
// (no vcpkg/gtest/Catch2), and this project must keep building via the
// existing Semi.slnx/vcxproj structure, so this header intentionally uses
// only the standard library instead of pulling in a third-party test
// framework.
//
// Usage:
//   SEMI_TEST(SomeDescriptiveName) {
//       SEMI_CHECK(condition);
//       SEMI_CHECK_EQ(actual, expected);
//   }
// Each SEMI_TEST body becomes a self-registering test case collected in
// Registry(); SemiTests/Main.cpp runs every registered case and reports
// pass/fail counts.

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace semitest {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

// Meyer's singleton: safe to populate from static initializers across
// multiple translation units regardless of dynamic-initialization order.
inline std::vector<TestCase>& Registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, const std::function<void()>& fn) {
        Registry().push_back(TestCase{name, fn});
    }
};

struct TestFailure {
    std::string message;
};

} // namespace semitest

#define SEMI_TEST(name)                                                          \
    static void name();                                                         \
    namespace {                                                                  \
    static const semitest::Registrar registrar_##name(#name, name);              \
    }                                                                            \
    static void name()

#define SEMI_CHECK(cond)                                                         \
    do {                                                                         \
        if (!(cond)) {                                                          \
            std::ostringstream oss;                                             \
            oss << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond;      \
            throw semitest::TestFailure{oss.str()};                             \
        }                                                                        \
    } while (0)

#define SEMI_CHECK_EQ(actual, expected)                                          \
    do {                                                                         \
        auto semitest_actual_value = (actual);                                   \
        auto semitest_expected_value = (expected);                               \
        if (!(semitest_actual_value == semitest_expected_value)) {               \
            std::ostringstream oss;                                             \
            oss << __FILE__ << ":" << __LINE__ << ": CHECK_EQ failed: " #actual  \
                << " == " #expected << " (actual=" << semitest_actual_value      \
                << ", expected=" << semitest_expected_value << ")";              \
            throw semitest::TestFailure{oss.str()};                             \
        }                                                                        \
    } while (0)
