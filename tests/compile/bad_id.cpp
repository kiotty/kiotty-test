#include "kiotty_test.hpp"

KT_TEST(UNIT_BAD_02, "없는 ID를 참조하면 컴파일되지 않는다.")
{
    auto missing = KT_PRE_CONDITION(UNIT_MISSING_01);
    KT_CHECK_PRECONDITION(1, missing);
}
int main() { return 0; }
