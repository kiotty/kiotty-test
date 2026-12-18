#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A-1", 1}};
KT_TEST_CASES(BAD_CASES, "A name has a minus sign.", (const Row& row, ROWS)) {}
int main() { return 0; }
