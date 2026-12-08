#include "kiotty_test.hpp"

KT_TEST(UNIT_FILE_B, "파일 b의 테스트다.")
{
    KT_STEP(1, "파일 b의 과정이다.") {
        KT_CRITERIA_TRUE(1, "파일 b의 통과조건이다.", true);
    }
}
