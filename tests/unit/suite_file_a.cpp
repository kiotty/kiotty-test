#include "kiotty_test.hpp"

KT_SUITE(B_SUITE, "UNIT_SUITE_Z");
KT_SUITE(A_SUITE, "UNIT_SUITE_X");

KT_TEST(UNIT_SUITE_BASE, "Y의 선행 TEST다.")
{
}

KT_TEST(UNIT_SUITE_X, "A_SUITE 첫 파일의 패턴에 맞는다.")
{
}

KT_POST_CONDITION(UNIT_SUITE_X, "X를 정리한다.")
{
}
