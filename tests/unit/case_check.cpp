// UT-79, UT-80, UT-81, UT-82, UT-85, UT-86: case groups of 1 to 4 axes, excluded combinations, independent cases,
// a shared pre condition environment, case selection by --filter and suites, and the CASES line of --list.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <string>

namespace {

struct Letter {
    const char* name;
    int value;
};

struct Mark {
    const char* name;
    int value;
};

constexpr Letter LETTERS[] = {{"A", 1}, {"B", 2}};
constexpr Mark MARKS[] = {{"p", 10}, {"q", 20}, {"r", 30}};
constexpr Letter BITS[] = {{"a", 0}, {"b", 1}};

constexpr bool isNotR(const Letter&, const Mark& mark) {
    return mark.value != 30;
}

int environment_creations = 0;
int recorded_sum = 0;

struct Serial {
    int serial;
};

}

KT_TEST(CASE_ENV_01, "The case environment is made once.", Serial) {
    ++environment_creations;
    KT_SUCCESS(Serial{environment_creations});
}

KT_TEST_CASES(T1, "One axis makes one case per row.", (const Letter& letter, LETTERS)) {
    KT_CRITERIA_LARGER_THAN(1, "The letter value is positive.", letter.value, 0);
}

KT_TEST_CASES(T2, "Two axes make every combination, and only B,q fails.", (const Letter& letter, LETTERS), (const Mark& mark, MARKS)) {
    KT_STEP(1, "The case records its values.") {
        recorded_sum += letter.value * 100 + mark.value;
    }
    KT_CRITERIA_NOT_EQUAL(1, "The combination is not B,q.", letter.value * 100 + mark.value, 220);
}

KT_TEST_CASES_IF(TV, "VALID drops the combinations with r.", isNotR, (const Letter& letter, LETTERS), (const Mark& mark, MARKS)) {
    KT_CRITERIA_NOT_EQUAL(1, "The mark is not r.", mark.value, 30);
    KT_CRITERIA_LARGER_THAN(2, "The letter value is positive.", letter.value, 0);
}

KT_TEST_CASES(T4, "Four axes make 16 cases.", (const Letter& first, BITS), (const Letter& second, BITS), (const Letter& third, BITS),
              (const Letter& fourth, BITS)) {
    KT_CRITERIA_NO_MORE_THAN(1, "The bit sum is at most 4.", first.value + second.value + third.value + fourth.value, 4);
}

KT_TEST_CASES(TE, "Every case sees the same environment.", (const Mark& mark, MARKS)) {
    auto environment = KT_PRE_CONDITION(CASE_ENV_01);
    KT_CHECK_PRECONDITION(1, environment);
    KT_CRITERIA_EQUAL(1, "The environment was made first.", environment.value().serial, 1);
    KT_CRITERIA_LARGER_THAN(2, "The mark is positive.", mark.value, 0);
}

KT_TEST(CASE_PLAIN_01, "A plain test sits among the cases.") {
    KT_CRITERIA_TRUE(1, "A plain test passes.", true);
}

KT_SUITE(CASE_SUITE, "T2[B,*]");

namespace {

std::string idOf(const kt::Results& results, uint32_t index) {
    const kt::TestResult& test = results.tests.pointer[index];
    return std::string(test.id.pointer, test.id.length);
}

const kt::CaseGroupResult* findGroup(const kt::Results& results, const char* id) {
    for (size_t index = 0; index < results.case_groups.length; ++index) {
        if (check::isText(results.case_groups.pointer[index].id, id)) {
            return &results.case_groups.pointer[index];
        }
    }
    return nullptr;
}

std::string listIds(const kt::Results& results, const kt::CaseGroupResult& group) {
    std::string text;
    for (uint32_t index = group.first_test_index; index < group.first_test_index + group.case_count; ++index) {
        text += (text.empty() ? "" : " ") + idOf(results, index);
    }
    return text;
}

void checkExpansion(check::Counter& counter) {
    const auto listed = kt::listTests(kt::RunOptions{});
    check::expect(counter, static_cast<bool>(listed), "listTests succeeds");
    const kt::Results& results = listed.value;
    check::expect(counter, results.case_groups.length == 5, "five case groups");
    const kt::CaseGroupResult* t1 = findGroup(results, "T1");
    const kt::CaseGroupResult* t2 = findGroup(results, "T2");
    const kt::CaseGroupResult* tv = findGroup(results, "TV");
    const kt::CaseGroupResult* t4 = findGroup(results, "T4");
    check::expect(counter, t1 != nullptr && listIds(results, *t1) == "T1[A] T1[B]", "one axis ids");
    check::expect(counter, t2 != nullptr && listIds(results, *t2) == "T2[A,p] T2[A,q] T2[A,r] T2[B,p] T2[B,q] T2[B,r]", "two axes, axis 1 outermost");
    check::expect(counter, t4 != nullptr && t4->case_count == 16 && idOf(results, t4->first_test_index) == "T4[a,a,a,a]" &&
                               idOf(results, t4->first_test_index + 1) == "T4[a,a,a,b]" && idOf(results, t4->first_test_index + 15) == "T4[b,b,b,b]",
                  "four axes, last axis innermost");
    check::expect(counter, tv != nullptr && listIds(results, *tv) == "TV[A,p] TV[A,q] TV[B,p] TV[B,q]" && tv->case_count == 4 && tv->excluded_count == 2,
                  "VALID excludes two combinations");
    check::expect(counter, t2 != nullptr && t2->axis_count == 2 && check::isText(t2->axis_names[0], "LETTERS") && check::isText(t2->axis_names[1], "MARKS") &&
                               t2->axis_values[1].length == 3 && check::isText(t2->axis_values[1].pointer[2], "r") && t2->excluded_count == 0 &&
                               check::isText(t2->summary, "Two axes make every combination, and only B,q fails."),
                  "group names, values and summary");
    const uint32_t bq = t2 == nullptr ? 0 : t2->first_test_index + 4;
    const kt::TestResult& case_bq = results.tests.pointer[bq];
    check::expect(counter, case_bq.case_group_index == static_cast<uint32_t>(t2 - results.case_groups.pointer) && case_bq.axis_value_indices[0] == 1 &&
                               case_bq.axis_value_indices[1] == 1 && case_bq.axis_value_indices[2] == kt::INVALID_ROW,
                  "case rows and group index");
    check::expect(counter, case_bq.step_count == 1 && case_bq.criteria_count == 1 && case_bq.first_step_index != results.tests.pointer[bq - 1].first_step_index,
                  "each case has its own step and criteria");
    const uint32_t plain = check::findTestIndex(results, "CASE_PLAIN_01");
    check::expect(counter, plain != kt::INVALID_INDEX && results.tests.pointer[plain].case_group_index == kt::INVALID_INDEX &&
                               results.tests.pointer[plain].axis_value_indices[0] == kt::INVALID_ROW,
                  "a plain test is not a case");
}

void checkRun(check::Counter& counter, char* program) {
    char* run_arguments[] = {program};
    check::CapturedText output{};
    check::CapturedText error{};
    recorded_sum = 0;
    const int exit_code = check::runCaptured(1, run_arguments, "case_report.txt", "case_report_error.txt", output, error);
    std::printf("%s", output.text);
    check::expect(counter, exit_code == 1 && std::strncmp(output.text, "RESULT total=33 passed=32 failed=1\n", 35) == 0,
                  "2 + 6 + 4 + 16 + 3 cases and 2 tests, one fails");
    check::expect(counter, check::contains(output, "FAIL T2[B,q] \"Two axes make every combination, and only B,q fails.\"\n"), "failure block id is the case id");
    check::expect(counter, recorded_sum == (1 + 2) * 3 * 100 + (10 + 20 + 30) * 2, "every case got the rows of its combination");
    check::expect(counter, environment_creations == 1, "the environment is made once for all cases");
    const kt::Results results = kt::viewResults();
    const uint32_t first_te = check::findTestIndex(results, "TE[p]");
    const uint32_t environment = check::findTestIndex(results, "CASE_ENV_01");
    check::expect(counter, first_te != kt::INVALID_INDEX && results.tests.pointer[first_te].status == kt::TestStatus::SUCCESS &&
                               results.tests.pointer[first_te + 2].status == kt::TestStatus::SUCCESS,
                  "cases that use the environment pass");
    check::expect(counter, environment != kt::INVALID_INDEX && results.pre_conditions.pointer[results.tests.pointer[first_te].first_pre_condition_index].target_test_index == environment,
                  "the case pre condition points at the environment test");
}

std::string runIds(const char* filter, const char* suite) {
    kt::RunOptions options{};
    if (filter != nullptr) {
        options.test_filter = kt::StringView{filter, std::strlen(filter)};
    }
    if (suite != nullptr) {
        options.suite_name = kt::StringView{suite, std::strlen(suite)};
    }
    if (!kt::runTests(options)) {
        return "error";
    }
    const kt::Results results = kt::viewResults();
    std::string text;
    for (size_t index = 0; index < results.tests.length; ++index) {
        if (results.tests.pointer[index].status != kt::TestStatus::NOT_RUN) {
            text += (text.empty() ? "" : " ") + idOf(results, static_cast<uint32_t>(index));
        }
    }
    return text;
}

void checkSelection(check::Counter& counter) {
    check::expect(counter, runIds("T2[*,r]", nullptr) == "T2[A,r] T2[B,r]", "filter T2[*,r]");
    check::expect(counter, runIds(nullptr, "CASE_SUITE") == "T2[B,p] T2[B,q] T2[B,r]", "suite T2[B,*]");
    check::expect(counter, runIds("T2*", nullptr) == "T2[A,p] T2[A,q] T2[A,r] T2[B,p] T2[B,q] T2[B,r]", "filter T2*");
    check::expect(counter, runIds("T2[A,?]", nullptr) == "T2[A,p] T2[A,q] T2[A,r]", "filter T2[A,?]");
    environment_creations = 0;
    check::expect(counter, runIds("TE[q]", nullptr) == "CASE_ENV_01 TE[q]", "a filtered case runs its environment first");
    check::expect(counter, environment_creations == 1, "the environment is made once in a filtered run");
}

void checkListText(check::Counter& counter, char* program) {
    char* list_arguments[] = {program, const_cast<char*>("--list")};
    check::CapturedText output{};
    check::CapturedText error{};
    check::runCaptured(2, list_arguments, "case_list.txt", "case_list_error.txt", output, error);
    check::expect(counter, check::contains(output, "CASES T2 axes=LETTERS,MARKS count=6 excluded=0\nTEST T2[A,p] \""), "CASES line before the first case");
    check::expect(counter, check::contains(output, "CASES TV axes=LETTERS,MARKS count=4 excluded=2\n"), "CASES line has the excluded count");
    check::expect(counter, check::contains(output, "CASES T1 axes=LETTERS count=2 excluded=0\n"), "one axis CASES line");
}

}

int main(int, char** arguments) {
    check::Counter counter{};
    checkExpansion(counter);
    checkRun(counter, arguments[0]);
    checkSelection(counter);
    checkListText(counter, arguments[0]);
    return check::finish(counter, "case_check");
}
