#include "kiotty_test.hpp"

// kt::hex takes only an integer or an enum value: a bool must not compile.
KT_TEST(UNIT_BAD_HEX_02, "bool 을 kt::hex 로 감싸면 컴파일되지 않는다.")
{
    KT_CRITERIA_EQUAL(1, "bool", kt::hex(true), true);
}
int main() { return 0; }
