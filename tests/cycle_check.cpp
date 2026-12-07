#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

namespace {

int body_count = 0;

}

KT_TEST_DECLARE(UNIT_CYCLE_B);

KT_TEST(UNIT_CYCLE_A, "B를 선행 조건으로 쓴다.")
{
    ++body_count;
    auto b = KT_PRE_CONDITION(UNIT_CYCLE_B);
    KT_CHECK_PRECONDITION(1, b);
}

KT_TEST(UNIT_CYCLE_B, "A를 선행 조건으로 쓴다.")
{
    ++body_count;
    auto a = KT_PRE_CONDITION(UNIT_CYCLE_A);
    KT_CHECK_PRECONDITION(1, a);
}

KT_TEST(UNIT_CYCLE_C, "순환과 관계없다.")
{
    ++body_count;
}

int main(int, char** arguments) {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::CYCLIC_PRECONDITION, "CYCLIC_PRECONDITION");
    check::expect(counter, body_count == 0, "no test body runs, not even C");
    const kt::Results results = kt::viewResults();
    for (size_t index = 0; index < results.tests.length; ++index) {
        check::expect(counter, results.tests.pointer[index].status == kt::TestStatus::NOT_RUN, "every test NOT_RUN");
    }
    char* run_arguments[] = {arguments[0]};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(1, run_arguments, "cycle_output.txt", "cycle_error.txt", output, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::NOT_RUN), "kt::run exit code NOT_RUN");
    check::expect(counter, check::contains(error, "kiotty-test: cyclic pre condition\n"), "reason line");
    check::expect(counter, body_count == 0, "kt::run runs nothing either");
    return check::finish(counter, "cycle_check");
}
