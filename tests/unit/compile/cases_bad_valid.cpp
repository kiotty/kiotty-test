#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}};
constexpr bool isKept(const Row& row) { return row.value > 0; }
KT_TEST_CASES_IF(BAD_CASES, "VALID takes one row for two axes.", isKept, (const Row& a, ROWS), (const Row& b, ROWS)) {}
int main() { return 0; }
