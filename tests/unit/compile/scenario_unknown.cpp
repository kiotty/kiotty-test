#include "kiotty_test.hpp"

KT_TEST(BAD_CALLER_01, "The scenario is not defined.") {
    KT_RUN_SCENARIO(1, Missing);
}
int main() { return 0; }
