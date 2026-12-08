#include "kiotty_test.hpp"

int dead_branch_body_count = 0;

namespace {

inline int readSmallValue() {
    return 2;
}

}

KT_TEST(UNIT_DEAD_01, "상수로 접히는 분기를 가진다.")
{
    ++dead_branch_body_count;
    const int value{2};
    KT_STEP(1, "항상 들어가는 과정이다.") {
    }
    if (value < 0) {
        KT_STEP(2, "상수 조건으로 죽은 과정이다.") {
            KT_CRITERIA_TRUE(1, "도달할 수 없다.", value < 0);
        }
    }
}

KT_TEST(UNIT_DEAD_02, "인라인된 함수 결과로 죽는 분기를 가진다.")
{
    ++dead_branch_body_count;
    if (readSmallValue() > 100) {
        auto environment = KT_PRE_CONDITION(UNIT_DEAD_01);
        KT_CHECK_PRECONDITION(1, environment);
        KT_STEP(1, "인라인된 결과로 죽은 과정이다.") {
            KT_CRITERIA_EQUAL(1, "값은 101이다.", readSmallValue(), 101);
        }
    }
}

KT_TEST(UNIT_DEAD_03, "항상 실패하는 통과조건 뒤에 과정이 있다.")
{
    ++dead_branch_body_count;
    KT_CRITERIA_EQUAL(1, "1은 2와 같지 않다.", 1, 2);
    KT_STEP(1, "실패 뒤의 과정이다.") {
        KT_CRITERIA_EQUAL(2, "실패 뒤의 통과조건이다.", 3, 3);
    }
}
