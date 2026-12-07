#include "kiotty_test.hpp"

#include "check.hpp"

#ifndef SUITE_COUNT
#error "SUITE_COUNT is required"
#endif

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    if (SUITE_COUNT > 63) {
        check::expect(counter, ran.code == kt::ErrorCode::TOO_MANY_SUITES, "64 suites is TOO_MANY_SUITES");
        check::expect(counter, kt::listTests(kt::RunOptions{}).code == kt::ErrorCode::TOO_MANY_SUITES, "listTests reports it too");
    } else {
        check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 1, "63 suites run");
        check::expect(counter, kt::viewResults().tests.length == 1 && kt::viewResults().tests.pointer[0].suite_mask == 0x7FFFFFFFFFFFFFFFull,
                      "the test is in all 63 suites");
    }
    return check::finish(counter, "suite_limit_check");
}
