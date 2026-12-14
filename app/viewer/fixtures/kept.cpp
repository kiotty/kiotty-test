// Written with --keep-values: the passed criteria keeps its values in the file too (CR-012).
#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

}

KT_TEST(FX_KEPT_PASS, "IS_NO_MORE_THAN passes with its values kept.")
{
    KT_STEP(1, "Measure.") {
        KT_CRITERIA_NO_MORE_THAN(1, "The time is at most 20.", read(12), 20);
    }
}

KT_TEST(FX_KEPT_FAIL, "IS_EQUAL fails.")
{
    KT_CRITERIA_EQUAL(1, "The value is 4.", read(3), 4);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
