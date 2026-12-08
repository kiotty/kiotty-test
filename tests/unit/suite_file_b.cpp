#include "kiotty_test.hpp"

KT_TEST_DECLARE(UNIT_SUITE_BASE);

KT_SUITE(A_SUITE, "UNIT_SUITE_Y*");

KT_TEST(UNIT_SUITE_Y1, "A_SUITE 둘째 파일의 패턴에 맞고 BASE를 쓴다.")
{
    auto base = KT_PRE_CONDITION(UNIT_SUITE_BASE);
    KT_CHECK_PRECONDITION(1, base);
}

KT_TEST(UNIT_SUITE_Z, "B_SUITE에만 속한다.")
{
}
