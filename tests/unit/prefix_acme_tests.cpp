#include "acme_test.hpp"

ACME_TEST(UNIT_SAME_01, "ACME 접두사 헤더의 테스트다.")
{
    ACME_STEP(1, "ACME 과정이다.") {
        ACME_CRITERIA_TRUE(1, "ACME 통과조건이다.", true);
    }
    ACME_STEP(2, "ACME 두 번째 과정이다.") {
    }
}

ACME_TEST(UNIT_ACME_ONLY_01, "ACME에만 있는 테스트다.")
{
}

ACME_SUITE(SHARED_SUITE, "UNIT_ACME_*");
