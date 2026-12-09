#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

}

KT_TEST(FX_PASS_SUM, "Adds two numbers.")
{
    KT_STEP(1, "Prepare the numbers.") {
        KT_CRITERIA_EQUAL(1, "The first number is 2.", read(2), 2);
    }
    KT_STEP(2, "Add them.") {
        KT_CRITERIA_EQUAL(2, "The sum is 5.", read(2) + read(3), 5);
    }
}

KT_TEST(FX_PASS_RANGE, "Checks a range.")
{
    KT_CRITERIA_IN_CLOSED_RANGE(1, "The value is between 1 and 3.", read(2), 1, 3);
    KT_CRITERIA_NEAR(2, "The value is near 2.", read(2) * 1.0, 2.0, 0.5);
}

KT_TEST(FX_PASS_FLAG, "Checks a flag.")
{
    KT_CRITERIA_TRUE(1, "The flag is set.", read(1) == 1);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
