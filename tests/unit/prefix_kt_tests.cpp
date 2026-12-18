#include "kiotty_test.hpp"

KT_TEST(UNIT_SAME_01, "원본 접두사 헤더의 테스트다.")
{
    KT_STEP(1, "원본 과정이다.") {
        KT_CRITERIA_TRUE(1, "원본 통과조건이다.", true);
    }
}

KT_SUITE(SHARED_SUITE, "UNIT_*");

namespace {
struct KtRow {
    const char* name;
    int value;
};
constexpr KtRow KT_ROWS[] = {{"ONE", 1}};
}

KT_SCENARIO(Shared, int value) {
    KT_CRITERIA_EQUAL(1, "원본 시나리오의 값이 1이다.", value, 1);
}

KT_TEST_CASES(UNIT_CASES, "원본 케이스 묶음이다.", (const KtRow& row, KT_ROWS)) {
    KT_RUN_SCENARIO(1, Shared, row.value);
}
