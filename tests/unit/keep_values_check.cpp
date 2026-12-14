// UT-72: --keep-values writes the values of passed criteria to the test file only.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"
#include "results_access.hpp"

#include <cstdint>
#include <cstring>
#include <string>

KT_TEST(UNIT_KEEP_PASS, "통과하는 비교다.")
{
    KT_CRITERIA_NO_MORE_THAN(1, "12는 20 이하다.", 12, 20);
}

KT_TEST(UNIT_KEEP_FAIL, "실패하는 비교다.")
{
    KT_CRITERIA_EQUAL(1, "3은 4가 아니다.", 3, 4);
}

namespace {

struct RunView {
    int exit_code;
    check::CapturedText report;
    check::EventModel model;
    bool is_passed_empty;
    uint32_t pass_index;
    uint32_t fail_index;
};

void runOnce(char* program, char* output_path, bool keep_values, const char* report_path, RunView& view) {
    char output_option[] = "--output";
    char keep_option[] = "--keep-values";
    char* arguments[] = {program, output_option, output_path, keep_option};
    check::CapturedText error{};
    view.exit_code = check::runCaptured(keep_values ? 4 : 3, arguments, report_path, "keep_values_error.txt", view.report, error);
    const kt::Results results = kt::viewResults();
    const kt::TestResult* passed = check::findTest(results, "UNIT_KEEP_PASS");
    const kt::TestResult* failed = check::findTest(results, "UNIT_KEEP_FAIL");
    view.is_passed_empty = false;
    view.pass_index = passed == nullptr ? 0 : passed->first_criteria_index;
    view.fail_index = failed == nullptr ? 0 : failed->first_criteria_index;
    if (passed != nullptr) {
        const kt::CriteriaResult& criteria = results.criterias.pointer[passed->first_criteria_index];
        view.is_passed_empty = criteria.actual.kind == kt::ValueKind::IS_EMPTY && criteria.expected.kind == kt::ValueKind::IS_EMPTY &&
                               criteria.expected2.kind == kt::ValueKind::IS_EMPTY && criteria.delta.kind == kt::ValueKind::IS_EMPTY;
    }
    const std::vector<unsigned char> bytes = check::readFileBytes(output_path);
    check::EventReader reader;
    reader.feed(bytes.data(), bytes.size());
    view.model = reader.model();
}

}

int main(int, char** arguments) {
    check::Counter counter{};
    char kept_path[] = "keep_values_a.ktf";
    char plain_path[] = "keep_values_b.ktf";
    static RunView kept{};
    static RunView plain{};
    runOnce(arguments[0], kept_path, true, "keep_values_report_a.txt", kept);
    runOnce(arguments[0], plain_path, false, "keep_values_report_b.txt", plain);
    const int failed = static_cast<int>(kt::ExitCode::SOME_FAILED);
    check::expect(counter, kept.exit_code == failed && plain.exit_code == failed, "both runs end with one failure");
    check::expect(counter, kept.model.has_end && plain.model.has_end && kept.model.criterias.size() == 2 && plain.model.criterias.size() == 2,
                  "both files read to the end");
    if (kept.model.criterias.size() == 2 && plain.model.criterias.size() == 2) {
        const check::ItemEntry& kept_pass = kept.model.criterias[kept.pass_index];
        const check::ItemEntry& kept_fail = kept.model.criterias[kept.fail_index];
        const check::ItemEntry& plain_pass = plain.model.criterias[plain.pass_index];
        const check::ItemEntry& plain_fail = plain.model.criterias[plain.fail_index];
        check::expect(counter, kept_pass.actual == "12" && kept_pass.expected == "20", "a.ktf keeps the passed values");
        check::expect(counter, plain_pass.actual.empty() && plain_pass.expected.empty() && plain_pass.expected2.empty() && plain_pass.delta.empty(),
                      "b.ktf has four empty values for the passed criteria");
        check::expect(counter, kept_fail.actual == "3" && kept_fail.expected == "4" && plain_fail.actual == "3" && plain_fail.expected == "4",
                      "both files keep the failed values");
    }
    check::expect(counter, kept.is_passed_empty && plain.is_passed_empty, "viewResults keeps no value for the passed criteria");
    check::expect(counter, kept.report.length == plain.report.length && std::memcmp(kept.report.text, plain.report.text, kept.report.length) == 0,
                  "the two reports are the same byte for byte");
    return check::finish(counter, "keep_values_check");
}
