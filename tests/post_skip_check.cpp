#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

namespace {

int post_body_count = 0;

}

KT_TEST(UNIT_SKIP_A, "실패하는 A다.")
{
    KT_CRITERIA_TRUE(1, "A는 일부러 실패한다.", false);
}

KT_POST_CONDITION(UNIT_SKIP_A, "A를 정리한다.")
{
    ++post_body_count;
}

int main(int, char** arguments) {
    check::Counter counter{};
    char* run_arguments[] = {arguments[0]};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(1, run_arguments, "post_skip_output.txt", "post_skip_error.txt", output, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::SOME_FAILED), "exit code SOME_FAILED");
    check::expect(counter, post_body_count == 0, "POST body does not run");
    const kt::TestResult* post = check::findTest(kt::viewResults(), "UNIT_SKIP_A", kt::TestKind::POST_CONDITION);
    check::expect(counter, post != nullptr && post->status == kt::TestStatus::FAIL, "POST FAIL");
    check::expect(counter, check::contains(output, "FAIL UNIT_SKIP_A POST \"A를 정리한다.\"\n  SKIPPED target failed\n"), "report gives the reason");
    return check::finish(counter, "post_skip_check");
}
