#include "kiotty_test.hpp"

KT_TEST(UNIT_BAD_01, "실패하는 선행 조건이다.")
{
    const bool value = true;
    KT_STEP(1, "일부러 실패한다.") {
        KT_CRITERIA_FALSE(1, "항상 참인 값은 거짓이어야 한다.", value);
    }
    KT_SUCCESS();
}

KT_TEST(UNIT_BAD_02, "실패한 선행 조건을 쓴다.")
{
    auto environment = KT_PRE_CONDITION(UNIT_BAD_01);
    KT_CHECK_PRECONDITION(1, environment);
}

KT_POST_CONDITION(UNIT_BAD_01, "실패한 선행 조건을 정리한다.")
{
}

KT_TEST(UNIT_GOOD_01, "통과하는 테스트다.")
{
}

KT_TEST(UNIT_RANGE_01, "범위 실패 값을 보인다.")
{
    KT_CRITERIA_IN_CLOSED_RANGE(1, "5는 1과 3 사이가 아니다.", 5, 1, 3);
}

KT_TEST(UNIT_NEAR_01, "근접 실패 값을 보인다.")
{
    KT_CRITERIA_NEAR(1, 2, "10은 1에서 2 안에 있지 않다.", 10, 1, 2);
}

KT_SUITE(GOOD_SUITE, "UNIT_GOOD_*");
