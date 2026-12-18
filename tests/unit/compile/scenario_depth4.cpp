#include "kiotty_test.hpp"

KT_SCENARIO(Deep) {
    KT_STEP(1, 2, 3, 4, "A scenario number of four levels has five with the call.") {}
}
int main() { return 0; }
