#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstring>

namespace {

bool isStatus(const kt::Results& results, const char* id, kt::TestKind kind, kt::TestStatus status) {
    const kt::TestResult* test = check::findTest(results, id, kind);
    return test != nullptr && test->status == status;
}

uint64_t maskOf(const kt::Results& results, const char* id) {
    const kt::TestResult* test = check::findTest(results, id);
    return test == nullptr ? ~uint64_t{0} : test->suite_mask;
}

}

int main() {
    check::Counter counter{};
    kt::RunOptions options{};
    options.suite_name = kt::StringView{"A_SUITE", 7};
    const auto ran = kt::runTests(options);
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.total_count == 4 && ran.value.passed_count == 4,
                  "A_SUITE runs X, Y1, BASE and the POST of X");
    const kt::Results results = kt::viewResults();
    check::expect(counter, results.suites.length == 2, "two suites after merging");
    check::expect(counter, results.suites.length == 2 && check::isText(results.suites.pointer[0].name, "A_SUITE") &&
                               results.suites.pointer[0].suite_index == 0 && check::isText(results.suites.pointer[1].name, "B_SUITE") &&
                               results.suites.pointer[1].suite_index == 1,
                  "A_SUITE is 0 and B_SUITE is 1 by name order");
    check::expect(counter, maskOf(results, "UNIT_SUITE_X") == 1 && maskOf(results, "UNIT_SUITE_Y1") == 1, "patterns from both files are merged");
    check::expect(counter, maskOf(results, "UNIT_SUITE_Z") == 2 && maskOf(results, "UNIT_SUITE_BASE") == 0, "other masks");
    check::expect(counter, isStatus(results, "UNIT_SUITE_X", kt::TestKind::TEST, kt::TestStatus::SUCCESS), "X runs");
    check::expect(counter, isStatus(results, "UNIT_SUITE_Y1", kt::TestKind::TEST, kt::TestStatus::SUCCESS), "Y1 runs");
    check::expect(counter, isStatus(results, "UNIT_SUITE_BASE", kt::TestKind::TEST, kt::TestStatus::SUCCESS), "pre condition BASE runs");
    check::expect(counter, isStatus(results, "UNIT_SUITE_X", kt::TestKind::POST_CONDITION, kt::TestStatus::SUCCESS), "POST of X runs");
    check::expect(counter, isStatus(results, "UNIT_SUITE_Z", kt::TestKind::TEST, kt::TestStatus::NOT_RUN), "Z does not run");
    return check::finish(counter, "suite_check");
}
