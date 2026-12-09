#include "kiotty_test.hpp"

#include <cstdlib>

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

}

KT_TEST(FX_RUN_FIRST, "Ends normally.")
{
    KT_CRITERIA_EQUAL(1, "The value is 1.", read(1), 1);
}

KT_TEST(FX_RUN_SECOND, "Stops inside step 2.")
{
    KT_STEP(1, "Prepare.") {
        KT_CRITERIA_EQUAL(1, "The value is 2.", read(2), 2);
    }
    KT_STEP(2, "The process ends here.") {
        std::_Exit(3);
    }
}

KT_TEST(FX_RUN_THIRD, "Never starts.")
{
    KT_CRITERIA_TRUE(1, "Not reached.", true);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
