#include "acme_test.hpp"

ACME_TEST(UNIT_SAME_01, "ACME 접두사 헤더의 테스트다.")
{
    ACME_STEP(1, "ACME 과정이다.") {
        ACME_CRITERIA_TRUE(1, "ACME 통과조건이다.", true);
    }
    ACME_STEP(2, "ACME 두 번째 과정이다.") {
    }
}

ACME_TEST(UNIT_ACME_ONLY_01, "ACME에만 있는 테스트다.")
{
}

ACME_SUITE(SHARED_SUITE, "UNIT_ACME_*");

namespace {
struct AcmeRow {
    const char* name;
    int value;
};
constexpr AcmeRow ACME_ROWS[] = {{"ONE", 1}, {"TWO", 2}};
constexpr bool isAcmeKept(const AcmeRow& row) {
    return row.value > 0;
}
}

ACME_SCENARIO(Shared, int value) {
    ACME_CRITERIA_LARGER_THAN(1, "ACME 시나리오의 값이 양수다.", value, 0);
}

ACME_TEST_CASES_IF(UNIT_CASES, "ACME 케이스 묶음이다.", isAcmeKept, (const AcmeRow& row, ACME_ROWS)) {
    ACME_RUN_SCENARIO(1, Shared, row.value);
}
