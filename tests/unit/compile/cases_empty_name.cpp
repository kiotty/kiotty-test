#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"", 1}};
KT_TEST_CASES(BAD_CASES, "A name is empty.", (const Row& row, ROWS)) {}
int main() { return 0; }
