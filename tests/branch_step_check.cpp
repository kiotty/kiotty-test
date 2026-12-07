#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

volatile bool is_first_branch = true;

KT_TEST(UNIT_BRANCH_01, "실행 시점 값으로 갈리는 STEP을 가진다.")
{
    KT_STEP(1, "앞 과정이다.") {
    }
    if (is_first_branch) {
        KT_STEP(2, "들어가는 분기다.") {
        }
    } else {
        KT_STEP(3, "들어가지 않는 분기다.") {
        }
    }
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 1, "test passes");
    const kt::Results results = kt::viewResults();
    const kt::TestResult* test = check::findTest(results, "UNIT_BRANCH_01");
    check::expect(counter, test != nullptr && test->step_count == 3, "3 steps");
    if (test == nullptr || test->step_count != 3) {
        return check::finish(counter, "branch_step_check");
    }
    const kt::StepResult* steps = results.steps.pointer + test->first_step_index;
    check::expect(counter, steps[0].status == kt::StepStatus::SUCCESS, "step 1 SUCCESS");
    check::expect(counter, steps[1].status == kt::StepStatus::SUCCESS, "entered branch step 2 SUCCESS");
    check::expect(counter, steps[2].status == kt::StepStatus::TO_DO, "other branch step 3 TO_DO");
    check::expect(counter, test->status == kt::TestStatus::SUCCESS, "test SUCCESS");
    return check::finish(counter, "branch_step_check");
}
