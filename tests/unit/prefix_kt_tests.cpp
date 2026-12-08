#include "kiotty_test.hpp"

KT_TEST(UNIT_SAME_01, "원본 접두사 헤더의 테스트다.")
{
    KT_STEP(1, "원본 과정이다.") {
        KT_CRITERIA_TRUE(1, "원본 통과조건이다.", true);
    }
}

KT_SUITE(SHARED_SUITE, "UNIT_*");
