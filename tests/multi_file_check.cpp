#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

int main() {
    check::Counter counter{};
    const auto listed = kt::listTests(kt::RunOptions{});
    const kt::Results& results = listed.value;
    check::expect(counter, listed.code == kt::ErrorCode::SUCCESS, "listTests succeeds");
    check::expect(counter, results.tests.length == 3, "3 tests from 3 files");
    const char* const ids[] = {"UNIT_FILE_A", "UNIT_FILE_B", "UNIT_FILE_C"};
    for (const char* id : ids) {
        const kt::TestResult* test = check::findTest(results, id);
        check::expect(counter, test != nullptr, id);
        if (test == nullptr) {
            continue;
        }
        check::expect(counter, test->step_count == 1 && test->criteria_count == 1, "each test has its own step and criteria");
        const uint32_t test_index = static_cast<uint32_t>(test - results.tests.pointer);
        check::expect(counter, results.steps.pointer[test->first_step_index].test_index == test_index, "step belongs to its test");
        check::expect(counter, results.criterias.pointer[test->first_criteria_index].test_index == test_index, "criteria belongs to its test");
        check::expect(counter, results.criterias.pointer[test->first_criteria_index].step_index == test->first_step_index,
                      "criteria is placed under its step");
    }
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 3, "all 3 tests pass when run");
    return check::finish(counter, "multi_file_check");
}
