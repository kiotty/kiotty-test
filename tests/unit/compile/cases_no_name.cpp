#include "kiotty_test.hpp"

struct Row {
    const char* label;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}};
KT_TEST_CASES(BAD_CASES, "The row has no name member.", (const Row& row, ROWS)) {}
int main() { return 0; }
