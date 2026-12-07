#include "kiotty_test.hpp"

KT_TEST(UNIT_GOOD_01, "정상적으로 컴파일된다.")
{
    KT_STEP(1, 2, 3, 4, "네 단계") {
    }
}

int main() { return 0; }
