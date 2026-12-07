#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

namespace {

int passed_check_line = 0;

}

KT_TEST(UNIT_PRE_TARGET, "실패하는 선행 TEST다.")
{
    KT_CRITERIA_EQUAL(1, "1은 2가 아니다.", 1, 2);
}

KT_TEST(UNIT_PRE_USER, "실패한 선행 TEST를 쓴다.")
{
    auto target = KT_PRE_CONDITION(UNIT_PRE_TARGET);
    KT_CHECK_PRECONDITION(1, target);
    passed_check_line = __LINE__;
    KT_STEP(1, "도달하지 않는다.") {
    }
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 2, "both tests fail");
    check::expect(counter, passed_check_line == 0, "user test ends at KT_CHECK_PRECONDITION");
    const kt::Results results = kt::viewResults();
    const kt::TestResult* user = check::findTest(results, "UNIT_PRE_USER");
    check::expect(counter, user != nullptr && user->status == kt::TestStatus::FAIL && user->pre_condition_count == 1, "user test FAIL");
    if (user == nullptr || user->pre_condition_count != 1) {
        return check::finish(counter, "pre_failure_check");
    }
    const kt::PreConditionResult& pre_condition = results.pre_conditions.pointer[user->first_pre_condition_index];
    check::expect(counter, pre_condition.status == kt::CriteriaStatus::FAIL && check::isNumber(pre_condition.number, 1, 1), "pre condition 1 FAIL");
    check::expect(counter, results.steps.pointer[user->first_step_index].status == kt::StepStatus::TO_DO, "following STEP stays TO_DO");
    const kt::TestResult& target = results.tests.pointer[pre_condition.target_test_index];
    check::expect(counter, check::isText(target.id, "UNIT_PRE_TARGET") && check::isText(target.summary, "실패하는 선행 TEST다."),
                  "pre condition shows the target id and summary");
    return check::finish(counter, "pre_failure_check");
}
