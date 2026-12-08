// Tests for each judgement: comparisons, ranges, nearness, booleans and the recorded value texts.
#include "kiotty_test.hpp"


namespace {

// The optimizer cannot see through a volatile read, so every criteria is judged at run time.
volatile int five = 5;

int same() {
    return five;
}

}

KT_TEST(ST_COMPARE_EQUAL_SAME, "같은 값의 EQUAL")             { KT_CRITERIA_EQUAL(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_NOT_EQUAL_SAME, "같은 값의 NOT_EQUAL")     { KT_CRITERIA_NOT_EQUAL(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_LARGER_SAME, "같은 값의 LARGER_THAN")      { KT_CRITERIA_LARGER_THAN(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_SMALLER_SAME, "같은 값의 SMALLER_THAN")    { KT_CRITERIA_SMALLER_THAN(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_NO_LESS_SAME, "같은 값의 NO_LESS_THAN")    { KT_CRITERIA_NO_LESS_THAN(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_NO_MORE_SAME, "같은 값의 NO_MORE_THAN")    { KT_CRITERIA_NO_MORE_THAN(1, "비교", same(), 5); }
KT_TEST(ST_COMPARE_EQUAL_ABOVE, "1 큰 값의 EQUAL")            { KT_CRITERIA_EQUAL(1, "비교", same() + 1, 5); }
KT_TEST(ST_COMPARE_NOT_EQUAL_ABOVE, "1 큰 값의 NOT_EQUAL")    { KT_CRITERIA_NOT_EQUAL(1, "비교", same() + 1, 5); }
KT_TEST(ST_COMPARE_LARGER_ABOVE, "1 큰 값의 LARGER_THAN")     { KT_CRITERIA_LARGER_THAN(1, "비교", same() + 1, 5); }
KT_TEST(ST_COMPARE_SMALLER_ABOVE, "1 큰 값의 SMALLER_THAN")   { KT_CRITERIA_SMALLER_THAN(1, "비교", same() + 1, 5); }
KT_TEST(ST_COMPARE_NO_LESS_ABOVE, "1 큰 값의 NO_LESS_THAN")   { KT_CRITERIA_NO_LESS_THAN(1, "비교", same() + 1, 5); }
KT_TEST(ST_COMPARE_NO_MORE_ABOVE, "1 큰 값의 NO_MORE_THAN")   { KT_CRITERIA_NO_MORE_THAN(1, "비교", same() + 1, 5); }

KT_TEST(ST_RANGE_OPEN_LOW, "low의 OPEN")                      { KT_CRITERIA_IN_OPEN_RANGE(1, "범위", same(), 5, 9); }
KT_TEST(ST_RANGE_CLOSED_LOW, "low의 CLOSED")                  { KT_CRITERIA_IN_CLOSED_RANGE(1, "범위", same(), 5, 9); }
KT_TEST(ST_RANGE_HALF_OPEN_LOW, "low의 HALF_OPEN")            { KT_CRITERIA_IN_HALF_OPEN_RANGE(1, "범위", same(), 5, 9); }
KT_TEST(ST_RANGE_HALF_CLOSED_LOW, "low의 HALF_CLOSED")        { KT_CRITERIA_IN_HALF_CLOSED_RANGE(1, "범위", same(), 5, 9); }
KT_TEST(ST_RANGE_OPEN_HIGH, "high의 OPEN")                    { KT_CRITERIA_IN_OPEN_RANGE(1, "범위", same(), 1, 5); }
KT_TEST(ST_RANGE_CLOSED_HIGH, "high의 CLOSED")                { KT_CRITERIA_IN_CLOSED_RANGE(1, "범위", same(), 1, 5); }
KT_TEST(ST_RANGE_HALF_OPEN_HIGH, "high의 HALF_OPEN")          { KT_CRITERIA_IN_HALF_OPEN_RANGE(1, "범위", same(), 1, 5); }
KT_TEST(ST_RANGE_HALF_CLOSED_HIGH, "high의 HALF_CLOSED")      { KT_CRITERIA_IN_HALF_CLOSED_RANGE(1, "범위", same(), 1, 5); }

KT_TEST(ST_DELTA_NEAR, "차이가 delta와 같은 NEAR")
{
    KT_CRITERIA_NEAR(1, "정수", same() + 5, 8, 2);
    KT_CRITERIA_NEAR(2, "부동소수", same() + 5.0, 8.0, 2.0);
}

KT_TEST(ST_DELTA_STRICT, "차이가 delta와 같은 STRICTLY_NEAR")
{
    KT_CRITERIA_STRICTLY_NEAR(1, "정수", same() + 5, 8, 2);
}

KT_TEST(ST_DELTA_STRICT_FLOAT, "부동소수에서 차이가 delta와 같은 STRICTLY_NEAR")
{
    KT_CRITERIA_STRICTLY_NEAR(1, "부동소수", same() + 5.0, 8.0, 2.0);
}

KT_TEST(ST_VALUE_EQUAL, "EQUAL 실패 값")
{
    KT_CRITERIA_EQUAL(1, "같다", same() - 2, 4);
}

KT_TEST(ST_VALUE_RANGE, "범위 실패 값")
{
    KT_CRITERIA_IN_CLOSED_RANGE(1, "범위 안이다", same(), 1, 3);
}

KT_TEST(ST_VALUE_NEAR, "NEAR 실패 값")
{
    KT_CRITERIA_NEAR(1, "가깝다", same() - 3.5, 1.0, 0.1);
}

KT_TEST(ST_BOOL_TRUE, "참의 TRUE")
{
    KT_CRITERIA_TRUE(1, "참이다", same() == 5);
}

KT_TEST(ST_BOOL_FALSE, "참의 FALSE")
{
    KT_CRITERIA_FALSE(1, "거짓이다", same() == 5);
}
