// UT-83: more cases than max_case_count stop the run before any test runs.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdio>

namespace {

struct Row {
    const char* name;
    int value;
};

constexpr Row ROWS[] = {
    {"R00", 0},
    {"R01", 1},
    {"R02", 2},
    {"R03", 3},
    {"R04", 4},
    {"R05", 5},
    {"R06", 6},
    {"R07", 7},
    {"R08", 8},
    {"R09", 9},
    {"R10", 10},
    {"R11", 11},
    {"R12", 12},
    {"R13", 13},
    {"R14", 14},
    {"R15", 15},
    {"R16", 16},
    {"R17", 17},
    {"R18", 18},
    {"R19", 19},
    {"R20", 20},
    {"R21", 21},
    {"R22", 22},
    {"R23", 23},
    {"R24", 24},
    {"R25", 25},
    {"R26", 26},
    {"R27", 27},
    {"R28", 28},
    {"R29", 29},
    {"R30", 30},
    {"R31", 31},
    {"R32", 32},
    {"R33", 33},
    {"R34", 34},
    {"R35", 35},
    {"R36", 36},
    {"R37", 37},
    {"R38", 38},
    {"R39", 39},
    {"R40", 40},
    {"R41", 41},
    {"R42", 42},
    {"R43", 43},
    {"R44", 44},
    {"R45", 45},
    {"R46", 46},
    {"R47", 47},
    {"R48", 48},
    {"R49", 49},
    {"R50", 50},
    {"R51", 51},
    {"R52", 52},
    {"R53", 53},
    {"R54", 54},
    {"R55", 55},
    {"R56", 56},
    {"R57", 57},
    {"R58", 58},
    {"R59", 59},
    {"R60", 60},
    {"R61", 61},
    {"R62", 62},
    {"R63", 63}};

constexpr Row HALVES[] = {{"low", 0}, {"high", 1}};

// 64 x 64 x 2 combinations; all of the low half and one of the high half are valid: 4097 cases.
constexpr bool isKept(const Row& first, const Row& second, const Row& half) {
    return half.value == 0 || (first.value == 0 && second.value == 0);
}

int run_count = 0;

}

KT_TEST_CASES_IF(T, "4097 cases exceed the default limit.", isKept, (const Row& first, ROWS), (const Row& second, ROWS), (const Row& half, HALVES)) {
    ++run_count;
    KT_CRITERIA_NO_LESS_THAN(1, "The row values are not negative.", first.value + second.value + half.value, 0);
}

int main(int, char** arguments) {
    check::Counter counter{};
    std::remove("case_limit.ktev");
    char* run_arguments[] = {arguments[0], const_cast<char*>("--output"), const_cast<char*>("case_limit.ktev")};
    check::CapturedText output{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(3, run_arguments, "case_limit_output.txt", "case_limit_error.txt", output, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::NOT_RUN), "run exits with NOT_RUN");
    check::expect(counter, std::strcmp(error.text, "kiotty-test: T makes 4097 cases, more than max_case_count 4096\n") == 0, "reason line");
    check::expect(counter, output.length == 0 && run_count == 0, "no report and no test ran");
    const auto opened = kt::implementation::openFile(kt::StringView{"case_limit.ktev", 15}, kt::implementation::FileMode::READ);
    check::expect(counter, !opened, "the test file is not opened");
    kt::implementation::closeFile(opened.value);
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, !ran && ran.code == kt::ErrorCode::TOO_MANY_CASES && run_count == 0, "runTests reports TOO_MANY_CASES");
    const auto listed = kt::listTests(kt::RunOptions{});
    check::expect(counter, !listed && listed.code == kt::ErrorCode::TOO_MANY_CASES && listed.value.tests.length == 0, "listTests reports TOO_MANY_CASES");
    kt::RunOptions raised{};
    raised.max_case_count = 5000;
    const auto raised_run = kt::runTests(raised);
    check::expect(counter, static_cast<bool>(raised_run) && raised_run.value.total_count == 4097 && raised_run.value.passed_count == 4097 && run_count == 4097,
                  "max_case_count 5000 runs 4097 cases");
    return check::finish(counter, "case_limit_check");
}
