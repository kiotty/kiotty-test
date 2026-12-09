#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

}

KT_SUITE(FX_PARSER, "FX_PARSER_*");
KT_SUITE(FX_LEXER, "FX_LEXER_??");
KT_SUITE(FX_ALL, "FX_PARSER_*", "FX_LEXER_*");

KT_TEST(FX_PARSER_DEPTH, "Steps go four levels deep.")
{
    KT_STEP(1, "First level.") {
    }
    KT_STEP(2, 1, "Second level.") {
    }
    KT_STEP(2, 1, 2, "Third level.") {
    }
    KT_STEP(2, 1, 2, 3, "Fourth level.") {
        KT_CRITERIA_EQUAL(2, 1, 2, 3, "The value is 4.", read(4), 4);
    }
}

KT_TEST(FX_PARSER_SECOND, "Second parser test.")
{
    KT_CRITERIA_TRUE(1, "The value is set.", read(1) == 1);
}

KT_TEST(FX_LEXER_01, "First lexer test.")
{
    KT_CRITERIA_EQUAL(1, "The value is 1.", read(1), 1);
}

KT_TEST(FX_OUTSIDE, "Not in a suite.")
{
    KT_CRITERIA_EQUAL(1, "The value is 1.", read(1), 1);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
