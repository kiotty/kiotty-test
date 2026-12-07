#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

int main(int, char** arguments) {
    check::Counter counter{};
    char* run_arguments[] = {arguments[0]};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(1, run_arguments, "report_fail_output.txt", "report_fail_error.txt", output, error);
    std::printf("%s", output.text);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::SOME_FAILED), "exit code SOME_FAILED");
    check::expect(counter, std::strncmp(output.text, "RESULT total=6 passed=1 failed=5\n", 33) == 0, "first line");
    check::expect(counter, check::contains(output, "FAIL UNIT_BAD_01 \"실패하는 선행 조건이다.\"\n"
                                                   "  STEP 1 \"일부러 실패한다.\"\n"
                                                   "  CRITERIA 1 IS_FALSE \"항상 참인 값은 거짓이어야 한다.\" at "),
                  "criteria block has id, step and criteria");
    check::expect(counter, check::contains(output, "report_fail_tests.cpp:7\n  expected=false actual=true\n"), "criteria block has file:line and values");
    check::expect(counter, check::contains(output, "FAIL UNIT_BAD_02 \"실패한 선행 조건을 쓴다.\"\n"
                                                   "  PRE 1 UNIT_BAD_01 \"실패하는 선행 조건이다.\" at "),
                  "pre condition block has target id and summary");
    check::expect(counter, check::contains(output, "report_fail_tests.cpp:15\n"), "pre condition block has file:line");
    check::expect(counter, check::contains(output, "FAIL UNIT_BAD_01 POST \"실패한 선행 조건을 정리한다.\"\n  SKIPPED target failed\n"),
                  "skipped post block");
    check::expect(counter, check::contains(output, "  low=1 high=3 actual=5\n"), "range values");
    check::expect(counter, check::contains(output, "  expected=1 delta=2 actual=10\n"), "near values");
    check::expect(counter, !check::contains(output, "UNIT_GOOD_01"), "passing test is not reported");
    check::expect(counter, check::countLines(output) == 1 + 4 + 2 + 2 + 3 + 3, "line count");
    return check::finish(counter, "report_fail_check");
}
