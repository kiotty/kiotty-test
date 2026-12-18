#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}};
KT_TEST_CASES(BAD_CASES, "A case group.", (const Row& row, ROWS)) {}
KT_TEST(BAD_USER_01, "A case group is used as a pre condition.") {
    auto environment = KT_PRE_CONDITION(BAD_CASES);
    KT_CHECK_PRECONDITION(1, environment);
}
int main() { return 0; }
