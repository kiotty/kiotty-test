#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

KT_TEST(UNIT_NUMBER_BASE, "선행 조건의 대상이다.")
{
}

KT_TEST(UNIT_NUMBER_01, "네 단계 번호를 쓴다.")
{
    auto environment = KT_PRE_CONDITION(UNIT_NUMBER_BASE);
    KT_CHECK_PRECONDITION(1, 1, 1, 1, environment);
    KT_CHECK_PRECONDITION(1, environment);
    KT_CHECK_PRECONDITION(1, 1, 1, environment);
    KT_CHECK_PRECONDITION(1, 1, environment);
    KT_STEP(1, 1, 1, 1, "깊이 4") {
        KT_CRITERIA_TRUE(1, 1, 1, 1, "깊이 4", true);
    }
    KT_STEP(1, "깊이 1") {
        KT_CRITERIA_TRUE(1, "깊이 1", true);
    }
    KT_STEP(1, 1, 1, "깊이 3") {
        KT_CRITERIA_TRUE(1, 1, 1, "깊이 3", true);
    }
    KT_STEP(1, 1, "깊이 2") {
        KT_CRITERIA_TRUE(1, 1, "깊이 2", true);
    }
    KT_STEP(2, "다른 가지") {
        KT_CRITERIA_TRUE(2, 1, "부모가 없는 깊이 2", true);
    }
}

namespace {

template <typename Item>
void checkChain(check::Counter& counter, const Item* items, uint32_t first, const char* what) {
    check::expect(counter, check::isNumber(items[first].number, 1, 1), what);
    check::expect(counter, check::isNumber(items[first + 1].number, 2, 1, 1), what);
    check::expect(counter, check::isNumber(items[first + 2].number, 3, 1, 1, 1), what);
    check::expect(counter, check::isNumber(items[first + 3].number, 4, 1, 1, 1, 1), what);
    check::expect(counter, items[first].parent_index == kt::INVALID_INDEX, what);
    check::expect(counter, items[first + 1].parent_index == first, what);
    check::expect(counter, items[first + 2].parent_index == first + 1, what);
    check::expect(counter, items[first + 3].parent_index == first + 2, what);
}

}

int main() {
    check::Counter counter{};
    const kt::Results results = kt::listTests(kt::RunOptions{}).value;
    const kt::TestResult* test = check::findTest(results, "UNIT_NUMBER_01");
    check::expect(counter, test != nullptr, "test exists");
    if (test == nullptr) {
        return check::finish(counter, "numbering_check");
    }
    check::expect(counter, test->pre_condition_count == 4 && test->step_count == 5 && test->criteria_count == 5, "item counts");
    checkChain(counter, results.pre_conditions.pointer, test->first_pre_condition_index, "pre condition numbers and parents");
    checkChain(counter, results.steps.pointer, test->first_step_index, "step numbers and parents");
    checkChain(counter, results.criterias.pointer, test->first_criteria_index, "criteria numbers and parents");
    const uint32_t last_step = test->first_step_index + 4;
    check::expect(counter, check::isNumber(results.steps.pointer[last_step].number, 1, 2), "step 2 sorts last");
    const uint32_t last_criteria = test->first_criteria_index + 4;
    check::expect(counter, check::isNumber(results.criterias.pointer[last_criteria].number, 2, 2, 1), "criteria 2.1 sorts last");
    check::expect(counter, results.criterias.pointer[last_criteria].parent_index == kt::INVALID_INDEX, "criteria 2.1 has no parent");
    const uint32_t base = check::findTestIndex(results, "UNIT_NUMBER_BASE");
    check::expect(counter, results.pre_conditions.pointer[test->first_pre_condition_index].target_test_index == base, "pre condition target");
    return check::finish(counter, "numbering_check");
}
