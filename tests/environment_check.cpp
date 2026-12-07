#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <utility>

namespace {

char destroyed_names[8];
int destroyed_count = 0;
int destroyed_before_end = -1;

}

struct Resource {
    char name;
    int value;
    bool is_alive;

    Resource(char given_name, int given_value) : name(given_name), value(given_value), is_alive(true) {}
    Resource(Resource&& other) noexcept : name(other.name), value(other.value), is_alive(other.is_alive) {
        other.is_alive = false;
    }
    Resource(const Resource&) = delete;
    Resource& operator=(const Resource&) = delete;
    Resource& operator=(Resource&&) = delete;

    ~Resource() {
        if (is_alive && destroyed_count < 8) {
            destroyed_names[destroyed_count++] = name;
        }
    }
};

KT_TEST(UNIT_ENVIRONMENT_A, "환경 A를 돌려준다.", Resource)
{
    KT_SUCCESS(Resource('A', 11));
}

KT_TEST(UNIT_ENVIRONMENT_B, "환경 B를 돌려준다.", Resource)
{
    KT_SUCCESS(Resource('B', 22));
}

KT_TEST(UNIT_ENVIRONMENT_USER, "환경 A와 B를 쓴다.")
{
    auto first = KT_PRE_CONDITION(UNIT_ENVIRONMENT_A);
    auto second = KT_PRE_CONDITION(UNIT_ENVIRONMENT_B);
    KT_CHECK_PRECONDITION(1, first);
    KT_CHECK_PRECONDITION(2, second);
    KT_STEP(1, "받은 환경을 확인한다.") {
        KT_CRITERIA_EQUAL(1, "A의 값은 11이다.", first.value().value, 11);
        KT_CRITERIA_EQUAL(2, "B의 값은 22다.", second.value().value, 22);
        KT_CRITERIA_TRUE(3, "A와 B는 살아 있다.", first.value().is_alive && second.value().is_alive);
        KT_CRITERIA_TRUE(4, "같은 객체를 두 번 얻는다.", &first.value() == &KT_PRE_CONDITION(UNIT_ENVIRONMENT_A).value());
    }
    destroyed_before_end = destroyed_count;
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.passed_count == 3, "all 3 tests pass");
    check::expect(counter, destroyed_before_end == 0, "no environment is destroyed while tests run");
    check::expect(counter, destroyed_count == 2, "each environment is destroyed once");
    check::expect(counter, destroyed_names[0] == 'B' && destroyed_names[1] == 'A', "destroyed in reverse order of creation: B then A");
    const auto again = kt::runTests(kt::RunOptions{});
    check::expect(counter, again.value.passed_count == 3 && destroyed_count == 4, "a second run creates and destroys them again");
    return check::finish(counter, "environment_check");
}
