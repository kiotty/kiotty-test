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

KT_TEST(UNIT_POST_A, "다른 TEST가 쓰는 A다.")
{
    record('A');
}

KT_POST_CONDITION(UNIT_POST_A, "A를 정리한다.")
{
    record('P');
}

KT_TEST(UNIT_POST_B, "A를 쓰고 실패하는 B다.")
{
    record('B');
    auto a = KT_PRE_CONDITION(UNIT_POST_A);
    KT_CHECK_PRECONDITION(1, a);
    KT_CRITERIA_TRUE(1, "B는 일부러 실패한다.", false);
}

KT_TEST(UNIT_POST_C, "B를 쓰는 C다.")
{
    record('C');
    auto b = KT_PRE_CONDITION(UNIT_POST_B);
    KT_CHECK_PRECONDITION(1, b);
}

KT_TEST(UNIT_POST_D, "A와 무관한 D다.")
{
    record('D');
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.total_count == 5, "5 tests run");
    check::expect(counter, run_count == 5, "every body runs once, including POST");
    int post_position = -1;
    int c_position = -1;
    for (int index = 0; index < run_count; ++index) {
        post_position = run_log[index] == 'P' ? index : post_position;
        c_position = run_log[index] == 'C' ? index : c_position;
    }
    check::expect(counter, post_position > c_position && c_position >= 0, "POST runs after the indirect user C");
    check::expect(counter, run_log[0] == 'A', "A runs first");
    const kt::Results results = kt::viewResults();
    const kt::TestResult* post = check::findTest(results, "UNIT_POST_A", kt::TestKind::POST_CONDITION);
    check::expect(counter, post != nullptr && post->status == kt::TestStatus::SUCCESS, "POST SUCCESS although users failed");
    const kt::TestResult* user_b = check::findTest(results, "UNIT_POST_B");
    const kt::TestResult* user_c = check::findTest(results, "UNIT_POST_C");
    check::expect(counter, user_b != nullptr && user_b->status == kt::TestStatus::FAIL, "B FAIL");
    check::expect(counter, user_c != nullptr && user_c->status == kt::TestStatus::FAIL, "C FAIL by its pre condition");
    return check::finish(counter, "post_order_check");
}
