// Tests for environments, pre conditions, post conditions and suites.
#include "kiotty_test.hpp"

#include <cstdio>
#include <utility>

namespace {

// The optimizer cannot see through a volatile read, so every criteria is judged at run time.
volatile bool is_normal = true;

bool isNormal() {
    return is_normal;
}

// Writes RELEASE <id> when the owning copy is destroyed, so that the release order is visible from outside.
struct Context {
    int id;
    bool is_owner;

    explicit Context(int given) : id(given), is_owner(true) {}
    Context(Context&& other) noexcept : id(other.id), is_owner(std::exchange(other.is_owner, false)) {}
    Context& operator=(Context&&) = delete;
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    ~Context() {
        if (is_owner) {
            std::fprintf(stderr, "RELEASE %d\n", id);
        }
    }
};

}

// Environments
KT_TEST(ST_ENV_A, "환경 7을 넘긴다.", Context)
{
    KT_SUCCESS(Context{7});
}

KT_TEST(ST_ENV_B, "환경 8을 넘긴다.", Context)
{
    KT_SUCCESS(Context{8});
}

KT_TEST(ST_ENV_USER, "두 환경을 받아 읽는다.")
{
    auto first = KT_PRE_CONDITION(ST_ENV_A);
    KT_CHECK_PRECONDITION(1, first);
    auto second = KT_PRE_CONDITION(ST_ENV_B);
    KT_CHECK_PRECONDITION(2, second);
    KT_CRITERIA_EQUAL(1, "첫 환경은 7이다.", first.value().id, 7);
    KT_CRITERIA_EQUAL(2, "둘째 환경은 8이다.", second.value().id, 8);
    std::fprintf(stderr, "USER_DONE\n");
}

KT_TEST(ST_END_PLAIN, "환경 없이 실패 없이 끝난다.")
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

KT_TEST(ST_END_MISSING, "환경을 선언하고 넘기지 않는다.", Context)
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

// Pre conditions
KT_TEST_DECLARE(ST_PRE_BASE);

KT_TEST(ST_PRE_USER_1, "아래의 선행 TEST를 쓴다 1.")
{
    auto base = KT_PRE_CONDITION(ST_PRE_BASE);
    KT_CHECK_PRECONDITION(1, base);
}

KT_TEST(ST_PRE_USER_2, "아래의 선행 TEST를 쓴다 2.")
{
    auto base = KT_PRE_CONDITION(ST_PRE_BASE);
    KT_CHECK_PRECONDITION(1, base);
}

KT_TEST(ST_PRE_BASE, "선행 TEST")
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

KT_TEST(ST_PRE_BROKEN, "깨진 준비")
{
    KT_CRITERIA_FALSE(1, "거짓이다.", isNormal());
}

KT_TEST(ST_PRE_CHECKED, "실패한 선행 조건을 확인한다.")
{
    auto broken = KT_PRE_CONDITION(ST_PRE_BROKEN);
    KT_CHECK_PRECONDITION(1, broken);
    std::fprintf(stderr, "AFTER_CHECK\n");
}

// Post conditions: A <- B <- C, a failing user of A, and a failing X.
KT_TEST(ST_POST_A, "A")
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

KT_TEST(ST_POST_B, "A를 쓰는 B")
{
    auto a = KT_PRE_CONDITION(ST_POST_A);
    KT_CHECK_PRECONDITION(1, a);
}

KT_TEST(ST_POST_C, "B를 쓰는 C")
{
    auto b = KT_PRE_CONDITION(ST_POST_B);
    KT_CHECK_PRECONDITION(1, b);
}

KT_TEST(ST_POST_FAILING_USER, "A를 쓰고 실패한다.")
{
    auto a = KT_PRE_CONDITION(ST_POST_A);
    KT_CHECK_PRECONDITION(1, a);
    KT_CRITERIA_FALSE(1, "거짓이다.", isNormal());
}

KT_POST_CONDITION(ST_POST_A, "A를 정리한다.")
{
}

KT_TEST(ST_POST_X, "실패하는 X")
{
    KT_CRITERIA_FALSE(1, "거짓이다.", isNormal());
}

KT_POST_CONDITION(ST_POST_X, "X를 정리한다.")
{
    std::fprintf(stderr, "POST_X_BODY\n");
}

// Suites
KT_TEST(ST_CTX_01, "Suite 밖의 선행 TEST")
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

KT_POST_CONDITION(ST_CTX_01, "Suite 밖의 선행 TEST를 정리한다.")
{
}

KT_TEST(ST_FILE_01, "Suite 안에서 선행 TEST를 쓴다.")
{
    auto context = KT_PRE_CONDITION(ST_CTX_01);
    KT_CHECK_PRECONDITION(1, context);
}

KT_TEST(ST_FILE_02, "Suite 안의 TEST")
{
    KT_CRITERIA_TRUE(1, "참이다.", isNormal());
}

KT_SUITE(ST_FILE_SUITE, "ST_FILE_*");
KT_SUITE(ST_PASSING, "ST_ID_*", "ST_STEP_FLOW", "ST_BOOL_TRUE");
KT_SUITE(ST_TWO_FAILURES, "ST_ID_*", "ST_BOOL_*", "ST_STEP_FAIL");
