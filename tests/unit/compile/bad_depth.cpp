#include "kiotty_test.hpp"

KT_TEST(UNIT_BAD_01, "번호가 다섯 개면 컴파일되지 않는다.")
{
    KT_STEP(1, 2, 3, 4, 5, "다섯 단계") {
    }
}
int main() { return 0; }
