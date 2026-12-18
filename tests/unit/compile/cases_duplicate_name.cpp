#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}, {"A", 2}};
KT_TEST_CASES(BAD_CASES, "Two rows have the same name.", (const Row& row, ROWS)) {}
int main() { return 0; }
