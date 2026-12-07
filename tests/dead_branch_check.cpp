#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

extern int dead_branch_body_count;

int main() {
    check::Counter counter{};
    const auto listed = kt::listTests(kt::RunOptions{});
    check::expect(counter, listed.code == kt::ErrorCode::SUCCESS, "listTests succeeds");
    const kt::Results& results = listed.value;
    const size_t total = results.tests.length + results.steps.length + results.criterias.length + results.pre_conditions.length;
    std::printf("tests=%zu steps=%zu criterias=%zu pre_conditions=%zu\n", results.tests.length, results.steps.length,
                results.criterias.length, results.pre_conditions.length);
    check::expect(counter, total == 12, "all 12 definitions survive optimization and linking");
    check::expect(counter, results.tests.length == 3, "3 tests");
    check::expect(counter, results.steps.length == 4, "4 steps");
    check::expect(counter, results.criterias.length == 4, "4 criterias");
    check::expect(counter, results.pre_conditions.length == 1, "1 pre condition");
    check::expect(counter, dead_branch_body_count == 0, "listTests does not run test bodies");
    for (size_t index = 0; index < results.tests.length; ++index) {
        check::expect(counter, results.tests.pointer[index].status == kt::TestStatus::NOT_RUN, "listed tests are NOT_RUN");
    }
    for (size_t index = 0; index < results.steps.length; ++index) {
        check::expect(counter, results.steps.pointer[index].status == kt::StepStatus::TO_DO, "listed steps are TO_DO");
    }
    for (size_t index = 0; index < results.criterias.length; ++index) {
        check::expect(counter, results.criterias.pointer[index].status == kt::CriteriaStatus::PENDING, "listed criterias are PENDING");
    }
    for (size_t index = 0; index < results.tests.length; ++index) {
        const kt::TestResult& test = results.tests.pointer[index];
        check::expect(counter, test.id.length > 0 && test.summary.length > 0 && test.location.line > 0, "test definition has content");
    }
    for (size_t index = 0; index < results.steps.length; ++index) {
        const kt::StepResult& step = results.steps.pointer[index];
        check::expect(counter, step.description.length > 0 && step.location.line > 0 && step.number.depth == 1, "step definition has content");
    }
    for (size_t index = 0; index < results.criterias.length; ++index) {
        const kt::CriteriaResult& criteria = results.criterias.pointer[index];
        check::expect(counter, criteria.description.length > 0 && criteria.location.line > 0 && criteria.number.depth == 1,
                      "criteria definition has content");
    }
    check::expect(counter, check::findTest(results, "UNIT_DEAD_01") != nullptr && check::findTest(results, "UNIT_DEAD_02") != nullptr &&
                               check::findTest(results, "UNIT_DEAD_03") != nullptr,
                  "all three tests are found by id");
    const uint32_t first = check::findTestIndex(results, "UNIT_DEAD_01");
    check::expect(counter, results.pre_conditions.length == 1 && results.pre_conditions.pointer[0].target_test_index == first,
                  "dead pre condition targets UNIT_DEAD_01");
    return check::finish(counter, "dead_branch_check");
}
