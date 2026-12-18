// UT-76, UT-77, UT-78, UT-86: scenario items per caller, scenario runs, dead branches, list and report lines.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

namespace {

struct ItemView {
    uint32_t first;
    uint32_t count;
};

const kt::StepResult* findStep(const kt::Results& results, uint32_t test_index, uint32_t depth, uint32_t first, uint32_t second = 0,
                               uint32_t third = 0) {
    for (size_t index = 0; index < results.steps.length; ++index) {
        const kt::StepResult& step = results.steps.pointer[index];
        if (step.test_index == test_index && check::isNumber(step.number, depth, first, second, third)) {
            return &step;
        }
    }
    return nullptr;
}

const kt::CriteriaResult* findCriteria(const kt::Results& results, uint32_t test_index, uint32_t depth, uint32_t first, uint32_t second = 0) {
    for (size_t index = 0; index < results.criterias.length; ++index) {
        const kt::CriteriaResult& criteria = results.criterias.pointer[index];
        if (criteria.test_index == test_index && check::isNumber(criteria.number, depth, first, second)) {
            return &criteria;
        }
    }
    return nullptr;
}

const kt::ScenarioResult* scenarioOf(const kt::Results& results, uint32_t scenario_index) {
    return scenario_index < results.scenarios.length ? &results.scenarios.pointer[scenario_index] : nullptr;
}

void checkList(check::Counter& counter) {
    const auto listed = kt::listTests(kt::RunOptions{});
    check::expect(counter, static_cast<bool>(listed), "listTests succeeds");
    const kt::Results& results = listed.value;
    const uint32_t a = check::findTestIndex(results, "SC_A_01");
    const uint32_t b = check::findTestIndex(results, "SC_B_01");
    const uint32_t d = check::findTestIndex(results, "SC_D_01");
    check::expect(counter, a != kt::INVALID_INDEX && b != kt::INVALID_INDEX && d != kt::INVALID_INDEX, "callers are listed");
    const kt::TestResult& test_a = results.tests.pointer[a];
    check::expect(counter, test_a.step_count == 3 && test_a.criteria_count == 2 && test_a.pre_condition_count == 1, "A has 3 steps, 2 criteria, 1 pre");
    const kt::StepResult* own = findStep(results, a, 1, 1);
    const kt::StepResult* scenario_first = findStep(results, a, 2, 2, 1);
    const kt::StepResult* scenario_second = findStep(results, a, 3, 2, 1, 2);
    check::expect(counter, own != nullptr && own->scenario_index == kt::INVALID_INDEX, "own step 1 is outside a scenario");
    check::expect(counter, scenario_first != nullptr && scenario_second != nullptr, "scenario steps are 2.1 and 2.1.2");
    check::expect(counter, scenario_second != nullptr && scenario_second->parent_index == static_cast<uint32_t>(scenario_first - results.steps.pointer),
                  "2.1.2 has parent 2.1");
    check::expect(counter, own != nullptr && scenario_first != nullptr && own < scenario_first && scenario_first < scenario_second,
                  "steps are in number order");
    const kt::ScenarioResult* scenario = scenario_first == nullptr ? nullptr : scenarioOf(results, scenario_first->scenario_index);
    check::expect(counter, scenario != nullptr && check::isText(scenario->name, "Shared") && check::isNumber(scenario->number, 1, 2) &&
                               scenario->test_index == a,
                  "scenario result is Shared number 2 of A");
    check::expect(counter, scenario != nullptr && scenario_first != nullptr && scenario->location.line < scenario_first->location.line &&
                               scenario->call_location.line > scenario_first->location.line,
                  "scenario item lines are in the scenario body, the call line is in the test");
    check::expect(counter, findCriteria(results, a, 2, 2, 1) != nullptr && findCriteria(results, a, 2, 2, 2) != nullptr, "criteria 2.1 and 2.2");
    check::expect(counter, results.pre_conditions.pointer[test_a.first_pre_condition_index].scenario_index != kt::INVALID_INDEX &&
                               check::isNumber(results.pre_conditions.pointer[test_a.first_pre_condition_index].number, 2, 2, 1),
                  "pre 2.1 is in the scenario");
    const kt::TestResult& test_b = results.tests.pointer[b];
    check::expect(counter, test_b.step_count == 4 && test_b.criteria_count == 4, "B has two copies of the scenario items");
    const kt::StepResult* b_first = findStep(results, b, 2, 1, 1);
    const kt::StepResult* b_third = findStep(results, b, 2, 3, 1);
    check::expect(counter, b_first != nullptr && b_third != nullptr && b_first->scenario_index != b_third->scenario_index, "two scenario results for B");
    const kt::TestResult& test_d = results.tests.pointer[d];
    check::expect(counter, test_d.step_count == 3 && findStep(results, d, 2, 2, 1) != nullptr && findStep(results, d, 2, 3, 1) != nullptr &&
                               findStep(results, d, 2, 4, 1) != nullptr,
                  "scenarios 2, 3 and 4 of the dead branches are listed");
    size_t scenario_count = 0;
    for (size_t index = 0; index < results.scenarios.length; ++index) {
        scenario_count += results.scenarios.pointer[index].test_index == d ? 1 : 0;
    }
    check::expect(counter, scenario_count == 3, "D has three scenario results");
}

void checkRun(check::Counter& counter) {
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, static_cast<bool>(ran) && ran.value.failed_count == 2, "B and F fail");
    const kt::Results results = kt::viewResults();
    const uint32_t p = check::findTestIndex(results, "SC_P_01");
    const uint32_t f = check::findTestIndex(results, "SC_F_01");
    const uint32_t b = check::findTestIndex(results, "SC_B_01");
    const uint32_t d = check::findTestIndex(results, "SC_D_01");
    check::expect(counter, results.tests.pointer[p].status == kt::TestStatus::SUCCESS, "P passes");
    check::expect(counter, findStep(results, p, 2, 1, 1)->status == kt::StepStatus::SUCCESS && findStep(results, p, 1, 3)->status == kt::StepStatus::SUCCESS,
                  "P steps 1.1 and 3 succeed");
    check::expect(counter, results.tests.pointer[f].status == kt::TestStatus::FAIL, "F fails");
    check::expect(counter, findStep(results, f, 3, 1, 1, 2)->status == kt::StepStatus::FAIL, "F step 1.1.2 is the failed step");
    check::expect(counter, findStep(results, f, 2, 1, 1)->status == kt::StepStatus::SUCCESS, "F step 1.1 succeeded before it");
    check::expect(counter, findStep(results, f, 1, 3)->status == kt::StepStatus::TO_DO, "F step 3 is not reached");
    const kt::CriteriaResult* failed = findCriteria(results, f, 2, 1, 1);
    check::expect(counter, failed != nullptr && failed->status == kt::CriteriaStatus::FAIL && check::formatted(failed->actual) == "7", "F criteria 1.1 fails with 7");
    check::expect(counter, findCriteria(results, b, 2, 1, 1)->status == kt::CriteriaStatus::SUCCESS &&
                               findCriteria(results, b, 2, 1, 2)->status == kt::CriteriaStatus::SUCCESS,
                  "B first call passes");
    check::expect(counter, findCriteria(results, b, 2, 3, 1)->status == kt::CriteriaStatus::FAIL &&
                               findCriteria(results, b, 2, 3, 2)->status == kt::CriteriaStatus::PENDING,
                  "B second call fails at 3.1");
    check::expect(counter, findStep(results, d, 2, 2, 1)->status == kt::StepStatus::SUCCESS && findStep(results, d, 2, 3, 1)->status == kt::StepStatus::TO_DO &&
                               findStep(results, d, 2, 4, 1)->status == kt::StepStatus::TO_DO,
                  "only the taken branch runs");
}

void checkText(check::Counter& counter, char* program) {
    char* list_arguments[] = {program, const_cast<char*>("--list")};
    check::CapturedText output{};
    check::CapturedText error{};
    check::runCaptured(2, list_arguments, "scenario_list.txt", "scenario_list_error.txt", output, error);
    check::expect(counter, check::contains(output, "TEST SC_A_01 \"A test calls a scenario as 2 after its own step.\"\n"
                                                   "  SCENARIO 2 Shared\n"
                                                   "  PRE 2.1 SC_ENV_01\n"
                                                   "  STEP 1 \"The test has its own step.\"\n"
                                                   "  STEP 2.1 \"The scenario starts.\"\n"),
                  "list writes the SCENARIO line before the first line of the call");
    check::expect(counter, !check::contains(output, "CASES "), "no CASES line without case groups");
    char* run_arguments[] = {program};
    check::runCaptured(1, run_arguments, "scenario_report.txt", "scenario_report_error.txt", output, error);
    std::printf("%s", output.text);
    check::expect(counter, check::contains(output, "FAIL SC_F_01 \"A failed scenario ends the test.\"\n"
                                                   "  SCENARIO 1 Shared at "),
                  "report writes the SCENARIO line of a failed scenario item");
    check::expect(counter, check::contains(output, "scenario_tests.cpp:45\n  STEP 1.1.2 \"The scenario goes one level down.\"\n"
                                                   "  CRITERIA 1.1 IS_EQUAL \"The value is zero.\" at "),
                  "the SCENARIO line has the call location, then the step and the criteria");
    check::expect(counter, check::contains(output, "scenario_tests.cpp:18\n  expected=0 actual=7\n"), "the criteria location is in the scenario body");
}

}

int main(int, char** arguments) {
    check::Counter counter{};
    checkList(counter);
    checkRun(counter);
    checkText(counter, arguments[0]);
    return check::finish(counter, "scenario_check");
}
