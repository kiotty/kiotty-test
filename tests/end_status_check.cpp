#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

struct Connection {
    int handle;
};

KT_TEST(UNIT_END_PLAIN, "환경 타입 없이 본문이 끝난다.")
{
    KT_STEP(1, "아무 것도 하지 않는다.") {
    }
}

KT_TEST(UNIT_END_MISSING, "환경 타입을 선언하고 KT_SUCCESS 없이 끝난다.", Connection)
{
    KT_STEP(1, "환경을 돌려주지 않는다.") {
    }
}

KT_TEST(UNIT_END_GIVEN, "환경 타입을 선언하고 KT_SUCCESS로 끝난다.", Connection)
{
    KT_SUCCESS(Connection{3});
}

int main(int, char** arguments) {
    check::Counter counter{};
    char* run_arguments[] = {arguments[0]};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(1, run_arguments, "end_status_output.txt", "end_status_error.txt", output, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::SOME_FAILED), "exit code SOME_FAILED");
    const kt::Results results = kt::viewResults();
    const kt::TestResult* plain = check::findTest(results, "UNIT_END_PLAIN");
    const kt::TestResult* missing = check::findTest(results, "UNIT_END_MISSING");
    const kt::TestResult* given = check::findTest(results, "UNIT_END_GIVEN");
    check::expect(counter, plain != nullptr && plain->status == kt::TestStatus::SUCCESS, "test without environment type is SUCCESS");
    check::expect(counter, missing != nullptr && missing->status == kt::TestStatus::FAIL, "missing KT_SUCCESS is FAIL");
    check::expect(counter, given != nullptr && given->status == kt::TestStatus::SUCCESS, "KT_SUCCESS(value) is SUCCESS");
    check::expect(counter, check::contains(output, "RESULT total=3 passed=2 failed=1\n"), "report first line");
    check::expect(counter, check::contains(output, "FAIL UNIT_END_MISSING \""), "report names the failed test");
    check::expect(counter, check::contains(output, "  MISSING_ENVIRONMENT test ended without KT_SUCCESS(value) at "), "report gives the reason");
    if (counter.failed_count > 0) {
        std::printf("%s", output.text);
    }
    return check::finish(counter, "end_status_check");
}
