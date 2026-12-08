// A user's program that runs the tests through kt::runTests and prints the result tree from kt::viewResults.
#include "kiotty_test.hpp"

#include <cstdint>
#include <cstdio>

KT_TEST(ST_TREE_BASE, "선행 TEST")
{
}

KT_TEST(ST_TREE, "결과 트리를 만든다.")
{
    auto base = KT_PRE_CONDITION(ST_TREE_BASE);
    KT_CHECK_PRECONDITION(1, base);
    KT_STEP(1, "첫 단계") {
        KT_CRITERIA_TRUE(1, "첫 통과조건", true);
    }
    KT_STEP(1, 1, "첫 단계의 하위 단계") {
        KT_CRITERIA_TRUE(1, 1, "첫 통과조건의 하위 조건", true);
    }
    KT_STEP(2, "둘째 단계") {
    }
}

namespace {

const char* const TEST_STATUS_NAMES[]{"NOT_RUN", "RUNNING", "SUCCESS", "FAIL"};
const char* const STEP_STATUS_NAMES[]{"TO_DO", "DOING", "SUCCESS", "FAIL"};
const char* const CRITERIA_STATUS_NAMES[]{"PENDING", "SUCCESS", "FAIL"};

void printNumber(const kt::Number& number) {
    for (uint8_t index = 0; index < number.depth; ++index) {
        std::printf(index == 0 ? "%u" : ".%u", number.values[index]);
    }
}

void printIndent(int depth) {
    for (int index = 0; index < depth; ++index) {
        std::printf("  ");
    }
}

// Items keep their parent as an index; children are printed under their parent ("subs").
template <typename Item, typename Print>
void printItems(const kt::Span<Item>& items, uint32_t first, uint32_t count, uint32_t parent, int depth, Print print) {
    for (uint32_t index = first; index < first + count; ++index) {
        if (items.pointer[index].parent_index == parent) {
            printIndent(depth);
            print(items.pointer[index]);
            printItems(items, first, count, index, depth + 1, print);
        }
    }
}

}

int main() {
    const kt::Result<kt::RunSummary, kt::ErrorCode> ran = kt::runTests(kt::RunOptions{});
    if (!ran) {
        return 2;
    }
    const kt::Results results = kt::viewResults();
    for (size_t test_index = 0; test_index < results.tests.length; ++test_index) {
        const kt::TestResult& test = results.tests.pointer[test_index];
        std::printf("TEST %.*s %s\n", static_cast<int>(test.id.length), test.id.pointer, TEST_STATUS_NAMES[static_cast<int>(test.status)]);
        std::printf("  pre_conditions\n");
        printItems(results.pre_conditions, test.first_pre_condition_index, test.pre_condition_count, kt::INVALID_INDEX, 2,
                   [&results](const kt::PreConditionResult& item) {
                       std::printf("PRE ");
                       printNumber(item.number);
                       const kt::TestResult& target = results.tests.pointer[item.target_test_index];
                       std::printf(" %.*s %s\n", static_cast<int>(target.id.length), target.id.pointer,
                                   CRITERIA_STATUS_NAMES[static_cast<int>(item.status)]);
                   });
        std::printf("  steps\n");
        printItems(results.steps, test.first_step_index, test.step_count, kt::INVALID_INDEX, 2, [](const kt::StepResult& item) {
            std::printf("STEP ");
            printNumber(item.number);
            std::printf(" %s\n", STEP_STATUS_NAMES[static_cast<int>(item.status)]);
        });
        std::printf("  criterias\n");
        printItems(results.criterias, test.first_criteria_index, test.criteria_count, kt::INVALID_INDEX, 2,
                   [](const kt::CriteriaResult& item) {
                       std::printf("CRITERIA ");
                       printNumber(item.number);
                       std::printf(" %s\n", CRITERIA_STATUS_NAMES[static_cast<int>(item.status)]);
                   });
    }
    return ran.value.failed_count == 0 ? 0 : 1;
}
