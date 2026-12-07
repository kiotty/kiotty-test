#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

namespace {

char run_log[8];
int run_count = 0;

void record(char name) {
    if (run_count < 8) {
        run_log[run_count++] = name;
    }
}

}

KT_TEST_DECLARE(UNIT_ORDER_BASE);

KT_TEST(UNIT_ORDER_USER_1, "아래의 선행 TEST를 쓰는 첫 TEST다.")
{
    record('1');
    auto base = KT_PRE_CONDITION(UNIT_ORDER_BASE);
    KT_CHECK_PRECONDITION(1, base);
}

KT_TEST(UNIT_ORDER_USER_2, "아래의 선행 TEST를 쓰는 둘째 TEST다.")
{
    record('2');
    auto base = KT_PRE_CONDITION(UNIT_ORDER_BASE);
    KT_CHECK_PRECONDITION(1, base);
}

KT_TEST(UNIT_ORDER_BASE, "맨 아래에 정의된 선행 TEST다.")
{
    record('B');
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 3, "all 3 tests pass");
    check::expect(counter, run_count == 3, "each test runs once");
    check::expect(counter, run_log[0] == 'B' && run_log[1] == '1' && run_log[2] == '2', "base first, then users in definition order");
    return check::finish(counter, "order_check");
}
