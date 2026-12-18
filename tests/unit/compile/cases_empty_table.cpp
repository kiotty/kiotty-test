#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {};
KT_TEST_CASES(BAD_CASES, "The table is empty.", (const Row& row, ROWS)) {}
int main() { return 0; }
