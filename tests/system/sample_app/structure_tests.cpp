// Tests whose structure (ID, summary, step and criteria numbers, branches) the system tests read from outside.
#include "kiotty_test.hpp"

#include <cstdio>

namespace {

// The optimizer cannot see through a volatile read, so every criteria is judged at run time.
volatile int input_offset = 0;

int readInput(int value) {
    return value + input_offset;
}

}

KT_TEST(ST_ID_A, "첫째")
{
    KT_CRITERIA_TRUE(1, "참이다.", true);
}

KT_TEST(ST_ID_B, "둘째")
{
    KT_CRITERIA_TRUE(1, "참이다.", true);
}

KT_TEST(ST_STEP_DEPTH, "STEP 번호가 네 단계까지 보인다.")
{
    KT_STEP(1, "첫 단계") {
    }
    KT_STEP(2, 1, "둘째 깊이") {
    }
    KT_STEP(2, 1, 2, "셋째 깊이") {
    }
    KT_STEP(2, 1, 2, 3, "넷째 깊이") {
    }
}

KT_TEST(ST_STEP_FLOW, "STEP 두 개를 차례로 지난다.")
{
    KT_STEP(1, "준비한다.") {
        KT_CRITERIA_EQUAL(1, "값이 1이다.", readInput(1), 1);
    }
    KT_STEP(2, "확인한다.") {
        KT_CRITERIA_EQUAL(2, "값이 2다.", readInput(2), 2);
    }
}

KT_TEST(ST_STEP_UNREACHED, "첫 STEP 전에 실패한다.")
{
    KT_CRITERIA_EQUAL(1, "값이 0이다.", readInput(1), 0);
    KT_STEP(1, "도달하지 않는다.") {
    }
}

KT_TEST(ST_STEP_FAIL, "STEP 1에서 실패하고 STEP 2에 가지 않는다.")
{
    KT_STEP(1, "실패한다.") {
        KT_CRITERIA_EQUAL(1, "값이 0이다.", readInput(1), 0);
    }
    KT_STEP(2, "도달하지 않는다.") {
    }
}

KT_TEST(ST_CRITERIA_STOP, "실패한 CRITERIA 뒤의 코드는 실행되지 않는다.")
{
    KT_CRITERIA_EQUAL(1, 1, "두 값이 같다.", readInput(3), 4);
    std::fprintf(stderr, "AFTER_CRITERIA\n");
}

KT_TEST(ST_BRANCH, "두 분기의 STEP과 CRITERIA가 모두 목록에 나온다.")
{
    std::fprintf(stderr, "BODY_RAN\n");
    if (readInput(1) == 1) {
        KT_STEP(1, "참 분기") {
            KT_CRITERIA_TRUE(1, "참 분기의 조건", true);
        }
    } else {
        KT_STEP(2, "거짓 분기") {
            KT_CRITERIA_FALSE(2, "거짓 분기의 조건", false);
        }
    }
}

KT_TEST(ST_REPORT, "실패 리포트에 위치와 값이 나온다.")
{
    KT_STEP(1, "준비한다.") {
    }
    KT_STEP(2, "계산한다.") {
        KT_CRITERIA_EQUAL(1, "합이 맞다.", readInput(1) + 2, 4);
    }
}
