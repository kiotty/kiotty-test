#include "kiotty_test.hpp"

// kt::hex takes only an integer or an enum value: a floating value must not compile.
KT_TEST(UNIT_BAD_HEX_01, "실수를 kt::hex 로 감싸면 컴파일되지 않는다.")
{
    KT_CRITERIA_EQUAL(1, "floating", kt::hex(1.0), 1.0);
}
int main() { return 0; }
