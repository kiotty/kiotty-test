#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdio>
#include <cstring>

int pre_run_body_count = 0;

KT_TEST(UNIT_PRE_RUN_01, "실행 전 검사용 테스트다.")
{
    ++pre_run_body_count;
}

KT_SUITE(KNOWN_SUITE, "UNIT_*");

namespace {

kt::StringView viewOf(const char* text) {
    return kt::StringView{text, std::strlen(text)};
}

bool isNothingRun(const kt::Results& results) {
    for (size_t index = 0; index < results.tests.length; ++index) {
        if (results.tests.pointer[index].status != kt::TestStatus::NOT_RUN) {
            return false;
        }
    }
    return pre_run_body_count == 0;
}

}

int main() {
    check::Counter counter{};
    kt::RunOptions unknown_suite{};
    unknown_suite.suite_name = viewOf("MISSING_SUITE");
    const auto suite_result = kt::runTests(unknown_suite);
    check::expect(counter, suite_result.code == kt::ErrorCode::UNKNOWN_SUITE, "unknown suite is UNKNOWN_SUITE");
    check::expect(counter, isNothingRun(kt::viewResults()), "unknown suite runs nothing");

    // A regular file stands where a folder should be, so the folder cannot be made.
    kt::implementation::closeFile(kt::implementation::openFile(viewOf("pre_run_blocker"), kt::implementation::FileMode::WRITE).value);
    kt::RunOptions bad_output{};
    bad_output.output_path = viewOf("pre_run_blocker/never/result.ktev");
    const auto output_result = kt::runTests(bad_output);
    check::expect(counter, output_result.code == kt::ErrorCode::FILE_OPEN_FAILED, "unwritable output is FILE_OPEN_FAILED");
    check::expect(counter, isNothingRun(kt::viewResults()), "unwritable output runs nothing");

    kt::RunOptions known_suite{};
    known_suite.suite_name = viewOf("KNOWN_SUITE");
    const auto known_result = kt::runTests(known_suite);
    check::expect(counter, known_result.code == kt::ErrorCode::SUCCESS && known_result.value.passed_count == 1 && pre_run_body_count == 1,
                  "known suite runs its test");
    return check::finish(counter, "pre_run_check");
}
