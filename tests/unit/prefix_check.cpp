#include "kiotty_test.hpp"
#include "acme_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

int main() {
    check::Counter counter{};
    const kt::Results original = kt::listTests(kt::RunOptions{}).value;
    check::expect(counter, original.tests.length == 1, "kt sees only its own test");
    check::expect(counter, original.steps.length == 1 && original.criterias.length == 1, "kt sees only its own items");
    check::expect(counter, original.suites.length == 1, "kt sees only its own suite");
    const kt::TestResult* kt_test = check::findTest(original, "UNIT_SAME_01");
    check::expect(counter, kt_test != nullptr && check::isText(kt_test->summary, "원본 접두사 헤더의 테스트다."), "kt test summary");

    const acme::Results renamed = acme::listTests(acme::RunOptions{}).value;
    check::expect(counter, renamed.tests.length == 2, "acme sees only its own tests");
    check::expect(counter, renamed.steps.length == 2 && renamed.criterias.length == 1, "acme sees only its own items");
    check::expect(counter, renamed.suites.length == 1, "acme sees only its own suite");
    bool has_acme_summary = false;
    for (size_t index = 0; index < renamed.tests.length; ++index) {
        const acme::TestResult& test = renamed.tests.pointer[index];
        const char summary[] = "ACME 접두사 헤더의 테스트다.";
        has_acme_summary = has_acme_summary ||
                           (test.summary.length == sizeof(summary) - 1 && std::memcmp(test.summary.pointer, summary, sizeof(summary) - 1) == 0);
    }
    check::expect(counter, has_acme_summary, "acme test summary");

    const auto kt_run = kt::runTests(kt::RunOptions{});
    const auto acme_run = acme::runTests(acme::RunOptions{});
    check::expect(counter, kt_run.value.total_count == 1 && kt_run.value.passed_count == 1, "kt runs its own test");
    check::expect(counter, acme_run.value.total_count == 2 && acme_run.value.passed_count == 2, "acme runs its own tests");
    return check::finish(counter, "prefix_check");
}
