// The native half of a user's Android test: seven TESTs in one shared library, five pass and two fail.
// The only Android specific line is KT_ENABLE_JNI; there is no JNI code.
#define KT_ENABLE_JNI
#include "kiotty_test.hpp"

namespace {

// The optimizer cannot see through a volatile read, so every criteria is judged at run time.
volatile int base = 1;

}

KT_TEST(ST_ANDROID_01, "첫 TEST가 성공한다.")
{
    KT_CRITERIA_EQUAL(1, "값이 1이다.", base, 1);
}

KT_TEST(ST_ANDROID_02, "둘째 TEST가 성공한다.")
{
    KT_STEP(1, "준비한다.") {
        KT_CRITERIA_TRUE(1, "참이다.", base == 1);
    }
}

KT_TEST(ST_ANDROID_03, "STEP 2에서 실패한다.")
{
    KT_STEP(1, "준비한다.") {
    }
    KT_STEP(2, "계산한다.") {
        KT_CRITERIA_EQUAL(1, "합이 4다.", base + 2, 4);
    }
}

KT_TEST(ST_ANDROID_04, "범위 안에 있다.")
{
    KT_CRITERIA_IN_CLOSED_RANGE(1, "1 이상 3 이하다.", base, 1, 3);
}

KT_TEST(ST_ANDROID_05, "환경을 넘긴다.", int)
{
    KT_SUCCESS(base + 6);
}

KT_TEST(ST_ANDROID_06, "환경을 받아 쓴다.")
{
    auto seven = KT_PRE_CONDITION(ST_ANDROID_05);
    KT_CHECK_PRECONDITION(1, seven);
    KT_CRITERIA_EQUAL(1, "환경이 7이다.", seven.value(), 7);
}

KT_TEST(ST_ANDROID_07, "거짓에서 실패한다.")
{
    KT_CRITERIA_TRUE(1, "참이어야 한다.", base == 0);
}
