// A user's program whose pre conditions form a cycle: nothing may run.
#include "kiotty_test.hpp"

#include <cstdio>

KT_TEST_DECLARE(ST_CYCLE_B);

KT_TEST(ST_CYCLE_A, "B를 쓰는 A")
{
    std::fprintf(stderr, "BODY_RAN\n");
    auto b = KT_PRE_CONDITION(ST_CYCLE_B);
    KT_CHECK_PRECONDITION(1, b);
}

KT_TEST(ST_CYCLE_B, "A를 쓰는 B")
{
    std::fprintf(stderr, "BODY_RAN\n");
    auto a = KT_PRE_CONDITION(ST_CYCLE_A);
    KT_CHECK_PRECONDITION(1, a);
}

KT_TEST(ST_CYCLE_FREE, "순환과 무관한 TEST")
{
    std::fprintf(stderr, "BODY_RAN\n");
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
