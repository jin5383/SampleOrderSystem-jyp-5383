// Test runner entry point for the SemiTests project. Runs every SEMI_TEST
// registered across the translation units in this project and reports a
// pass/fail summary. Returns a non-zero exit code if any test failed, so
// this can be wired into a CI step later if desired.

#include <iostream>

#include "TestFramework.h"

int main() {
    int failedCount = 0;
    int passedCount = 0;

    for (const semitest::TestCase& test : semitest::Registry()) {
        try {
            test.fn();
            ++passedCount;
            std::cout << "[PASS] " << test.name << "\n";
        } catch (const semitest::TestFailure& failure) {
            ++failedCount;
            std::cout << "[FAIL] " << test.name << " - " << failure.message << "\n";
        } catch (const std::exception& ex) {
            ++failedCount;
            std::cout << "[FAIL] " << test.name << " - unexpected exception: " << ex.what() << "\n";
        } catch (...) {
            ++failedCount;
            std::cout << "[FAIL] " << test.name << " - unexpected unknown exception\n";
        }
    }

    std::cout << "\n" << (passedCount + failedCount) << " tests run, " << passedCount << " passed, "
               << failedCount << " failed.\n";

    return failedCount == 0 ? 0 : 1;
}
