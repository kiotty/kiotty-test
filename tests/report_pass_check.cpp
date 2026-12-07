#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

KT_TEST(UNIT_REPORT_PASS_01, "통과하는 첫 테스트다.")
{
    KT_STEP(1, "통과한다.") {
        KT_CRITERIA_EQUAL(1, "1은 1이다.", 1, 1);
    }
}

KT_TEST(UNIT_REPORT_PASS_02, "통과하는 둘째 테스트다.")
{
}

int main(int, char** arguments) {
    check::Counter counter{};
    char* run_arguments[] = {arguments[0]};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(1, run_arguments, "report_pass_output.txt", "report_pass_error.txt", output, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::ALL_PASSED), "exit code ALL_PASSED");
    check::expect(counter, std::strcmp(output.text, "RESULT total=2 passed=2 failed=0\n") == 0, "report is exactly one line");
    check::expect(counter, error.length == 0, "no error output");
    return check::finish(counter, "report_pass_check");
}
