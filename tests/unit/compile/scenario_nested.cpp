#include "kiotty_test.hpp"

KT_SCENARIO(Inner) {}
KT_SCENARIO(Outer) {
    KT_RUN_SCENARIO(1, Inner);
}
int main() { return 0; }
