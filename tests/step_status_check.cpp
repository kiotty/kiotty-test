#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"
#include "event_reader.hpp"

KT_TEST(UNIT_STEP_FAIL, "STEP 2에서 실패한다.")
{
    KT_STEP(1, "첫 과정이다.") {
        KT_CRITERIA_TRUE(1, "첫 통과조건이다.", true);
    }
    KT_STEP(2, "실패하는 과정이다.") {
        KT_CRITERIA_EQUAL(2, "1은 2가 아니다.", 1, 2);
    }
    KT_STEP(3, "도달하지 않는 과정이다.") {
        KT_CRITERIA_TRUE(3, "도달하지 않는다.", true);
    }
}

KT_TEST(UNIT_STEP_PASS, "모든 STEP이 통과한다.")
{
    KT_STEP(1, "첫 과정이다.") {
        KT_CRITERIA_TRUE(1, "첫 통과조건이다.", true);
    }
    KT_STEP(2, "둘째 과정이다.") {
        KT_CRITERIA_TRUE(2, "둘째 통과조건이다.", true);
    }
    KT_STEP(3, "셋째 과정이다.") {
    }
}

namespace {

bool isSteps(const kt::Results& results, const kt::TestResult& test, kt::StepStatus first, kt::StepStatus second, kt::StepStatus third) {
    if (test.step_count != 3) {
        return false;
    }
    const kt::StepResult* steps = results.steps.pointer + test.first_step_index;
    return steps[0].status == first && steps[1].status == second && steps[2].status == third;
}

}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 1 && ran.value.failed_count == 1, "one pass one fail");
    const kt::Results results = kt::viewResults();
    const kt::TestResult* failed = check::findTest(results, "UNIT_STEP_FAIL");
    const kt::TestResult* passed = check::findTest(results, "UNIT_STEP_PASS");
    check::expect(counter, failed != nullptr && passed != nullptr, "both tests exist");
    if (failed == nullptr || passed == nullptr) {
        return check::finish(counter, "step_status_check");
    }
    check::expect(counter, isSteps(results, *passed, kt::StepStatus::SUCCESS, kt::StepStatus::SUCCESS, kt::StepStatus::SUCCESS),
                  "passing test: every STEP SUCCESS");
    check::expect(counter, isSteps(results, *failed, kt::StepStatus::SUCCESS, kt::StepStatus::FAIL, kt::StepStatus::TO_DO),
                  "failing test: STEP 1 SUCCESS, STEP 2 FAIL, STEP 3 TO_DO");
    check::expect(counter, passed->status == kt::TestStatus::SUCCESS && failed->status == kt::TestStatus::FAIL, "test statuses");
    const kt::CriteriaResult* criterias = results.criterias.pointer + failed->first_criteria_index;
    check::expect(counter, failed->criteria_count == 3 && criterias[0].status == kt::CriteriaStatus::SUCCESS &&
                               criterias[1].status == kt::CriteriaStatus::FAIL && criterias[2].status == kt::CriteriaStatus::PENDING,
                  "criteria statuses SUCCESS, FAIL, PENDING");
    check::expect(counter, criterias[1].step_index == failed->first_step_index + 1, "failed criteria points at STEP 2");

    const char* path = "step_status.ktev";
    kt::RunOptions options{};
    options.output_path = kt::StringView{path, std::strlen(path)};
    kt::runTests(options);
    const std::vector<unsigned char> bytes = check::readFileBytes(path);
    check::EventReader reader;
    reader.feed(bytes.data(), bytes.size());
    const auto stepChanges = [&reader](uint32_t first_step) {
        std::string sequence;
        for (const check::StatusChange& change : reader.model().changes) {
            if (change.kind == static_cast<uint16_t>(kt::file::RecordKind::CHANGE_STEP_STATUS) && change.index >= first_step &&
                change.index < first_step + 3) {
                sequence += static_cast<char>('1' + (change.index - first_step));
                sequence += static_cast<char>('0' + change.status);
                sequence += ' ';
            }
        }
        return sequence;
    };
    const std::string failed_sequence = stepChanges(failed->first_step_index);
    const std::string passed_sequence = stepChanges(passed->first_step_index);
    std::printf("failed steps: %s\npassed steps: %s\n", failed_sequence.c_str(), passed_sequence.c_str());
    check::expect(counter, failed_sequence == "11 12 21 23 ", "file: STEP 1 DOING, SUCCESS, STEP 2 DOING, FAIL, STEP 3 never");
    check::expect(counter, passed_sequence == "11 12 21 22 31 32 ", "file: each STEP DOING then SUCCESS");
    return check::finish(counter, "step_status_check");
}
