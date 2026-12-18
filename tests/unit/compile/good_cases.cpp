#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}, {"B_2", 2}};
constexpr bool isKept(const Row& row) { return row.value > 0; }

KT_TEST(GOOD_ENV_01, "The environment is ready.") {}

KT_SCENARIO(Check, int value) {
    auto environment = KT_PRE_CONDITION(GOOD_ENV_01);
    KT_CHECK_PRECONDITION(1, environment);
    KT_STEP(1, 2, 3, "A scenario number has three levels.") {}
    KT_CRITERIA_LARGER_THAN(1, "The value is positive.", value, 0);
}

KT_SCENARIO(Empty) {}

KT_TEST_CASES_IF(GOOD_CASES, "The cases compile.", isKept, (const Row& row, ROWS)) {
    KT_RUN_SCENARIO(1, Check, row.value);
    KT_RUN_SCENARIO(2, Empty);
}

int main() { return 0; }
