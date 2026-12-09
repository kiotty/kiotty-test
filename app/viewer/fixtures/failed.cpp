#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

double readReal(double value) {
    return value + offset;
}

}

KT_TEST(FX_FAIL_TRUE, "IS_TRUE fails.")
{
    KT_CRITERIA_TRUE(1, "The flag is set.", read(0) == 1);
}

KT_TEST(FX_FAIL_FALSE, "IS_FALSE fails.")
{
    KT_CRITERIA_FALSE(1, "The flag is clear.", read(1) == 1);
}

KT_TEST(FX_FAIL_EQUAL, "IS_EQUAL fails inside a step.")
{
    KT_STEP(1, "Prepare.") {
        KT_CRITERIA_EQUAL(1, "The first value is 1.", read(1), 1);
    }
    KT_STEP(2, "Compare.") {
        KT_CRITERIA_EQUAL(2, "The value is 4.", read(3), 4);
    }
    KT_STEP(3, "Not reached.") {
    }
}

KT_TEST(FX_FAIL_NOT_EQUAL, "IS_NOT_EQUAL fails.")
{
    KT_CRITERIA_NOT_EQUAL(1, "The value is not 3.", read(3), 3);
}

KT_TEST(FX_FAIL_LARGER, "IS_LARGER_THAN fails.")
{
    KT_CRITERIA_LARGER_THAN(1, "The value is larger than 3.", read(3), 3);
}

KT_TEST(FX_FAIL_SMALLER, "IS_SMALLER_THAN fails.")
{
    KT_CRITERIA_SMALLER_THAN(1, "The value is smaller than 3.", read(3), 3);
}

KT_TEST(FX_FAIL_NO_LESS, "IS_NO_LESS_THAN fails.")
{
    KT_CRITERIA_NO_LESS_THAN(1, "The value is at least 3.", read(2), 3);
}

KT_TEST(FX_FAIL_NO_MORE, "IS_NO_MORE_THAN fails.")
{
    KT_CRITERIA_NO_MORE_THAN(1, "The value is at most 3.", read(4), 3);
}

KT_TEST(FX_FAIL_OPEN, "IN_OPEN_RANGE fails.")
{
    KT_CRITERIA_IN_OPEN_RANGE(1, "The value is inside (1, 3).", read(1), 1, 3);
}

KT_TEST(FX_FAIL_CLOSED, "IN_CLOSED_RANGE fails inside a step.")
{
    KT_STEP(1, "Check the range.") {
        KT_CRITERIA_IN_CLOSED_RANGE(1, "The value is inside [1, 3].", read(5), 1, 3);
    }
}

KT_TEST(FX_FAIL_HALF_OPEN, "IN_HALF_OPEN_RANGE fails.")
{
    KT_CRITERIA_IN_HALF_OPEN_RANGE(1, "The value is inside [1, 3).", read(3), 1, 3);
}

KT_TEST(FX_FAIL_HALF_CLOSED, "IN_HALF_CLOSED_RANGE fails.")
{
    KT_CRITERIA_IN_HALF_CLOSED_RANGE(1, "The value is inside (1, 3].", read(1), 1, 3);
}

KT_TEST(FX_FAIL_NEAR, "IS_NEAR fails inside a step.")
{
    KT_STEP(1, "Check the distance.") {
        KT_CRITERIA_NEAR(1, "The value is near 1.", readReal(1.5), 1.0, 0.25);
    }
}

KT_TEST(FX_FAIL_STRICT, "IS_STRICTLY_NEAR fails.")
{
    KT_CRITERIA_STRICTLY_NEAR(1, "The value is strictly near 8.", read(10), 8, 2);
}

KT_TEST(FX_BROKEN_BASE, "A base test that fails.")
{
    KT_CRITERIA_TRUE(1, "The base is ready.", read(0) == 1);
}

KT_TEST(FX_SKIPPED_USER, "Uses the broken base.")
{
    auto base = KT_PRE_CONDITION(FX_BROKEN_BASE);
    KT_CHECK_PRECONDITION(1, base);
    KT_CRITERIA_TRUE(1, "Not reached.", true);
}

KT_TEST(FX_GOOD_BASE, "A base test that passes.")
{
    KT_CRITERIA_TRUE(1, "The base is ready.", read(1) == 1);
}

KT_TEST(FX_GOOD_USER, "Uses the good base.")
{
    auto base = KT_PRE_CONDITION(FX_GOOD_BASE);
    KT_CHECK_PRECONDITION(1, base);
    KT_CRITERIA_EQUAL(1, "The value is 1.", read(1), 1);
}

KT_POST_CONDITION(FX_GOOD_BASE, "Cleans the good base.")
{
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
