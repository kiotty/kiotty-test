#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}};
KT_TEST(BAD_CASES, "A test has the id of a case group.") {}
KT_TEST_CASES(BAD_CASES, "A case group.", (const Row& row, ROWS)) {}
int main() { return 0; }
