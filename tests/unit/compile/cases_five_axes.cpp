#include "kiotty_test.hpp"

struct Row {
    const char* name;
    int value;
};
constexpr Row ROWS[] = {{"A", 1}};
KT_TEST_CASES(BAD_CASES, "Five axes are too many.", (const Row& a, ROWS), (const Row& b, ROWS), (const Row& c, ROWS), (const Row& d, ROWS),
              (const Row& e, ROWS)) {}
int main() { return 0; }
