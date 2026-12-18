#include "kiotty_test.hpp"

#include "check.hpp"

#include <cstdint>
#include <limits>

namespace {

namespace ki = kt::implementation;

constexpr ki::Definition NODE = ki::defineAt(ki::DefinitionKind::CRITERIA, nullptr, __FILE__, __LINE__);

ki::RunContext makeContext() {
    return ki::RunContext{kt::INVALID_INDEX, kt::INVALID_INDEX, false, false, nullptr, {}};
}

struct ComparisonOutcome {
    bool is_equal;
    bool is_not_equal;
    bool is_larger;
    bool is_smaller;
    bool is_no_less;
    bool is_no_more;
};

template <typename Actual, typename Expected>
ComparisonOutcome compare(const Actual& actual, const Expected& expected) {
    ki::RunContext context = makeContext();
    return ComparisonOutcome{
        ki::checkEqual(context, NODE, actual, expected),       ki::checkNotEqual(context, NODE, actual, expected),
        ki::checkLargerThan(context, NODE, actual, expected),  ki::checkSmallerThan(context, NODE, actual, expected),
        ki::checkNoLessThan(context, NODE, actual, expected),  ki::checkNoMoreThan(context, NODE, actual, expected),
    };
}

bool isOutcome(const ComparisonOutcome& outcome, bool is_equal, bool is_not_equal, bool is_larger, bool is_smaller, bool is_no_less,
               bool is_no_more) {
    return outcome.is_equal == is_equal && outcome.is_not_equal == is_not_equal && outcome.is_larger == is_larger &&
           outcome.is_smaller == is_smaller && outcome.is_no_less == is_no_less && outcome.is_no_more == is_no_more;
}

template <typename Value>
void checkComparisons(check::Counter& counter, Value expected, Value larger, Value smaller, const char* type_name) {
    check::expect(counter, isOutcome(compare(expected, expected), true, false, false, false, true, true), type_name);
    check::expect(counter, isOutcome(compare(larger, expected), false, true, true, false, true, false), type_name);
    check::expect(counter, isOutcome(compare(smaller, expected), false, true, false, true, false, true), type_name);
}

void checkMixedComparisons(check::Counter& counter) {
    check::expect(counter, isOutcome(compare(-1, 1u), false, true, false, true, false, true), "-1 is smaller than 1u");
    check::expect(counter, isOutcome(compare(std::numeric_limits<uint64_t>::max(), -1), false, true, true, false, true, false),
                  "uint64 max is larger than -1");
    check::expect(counter, isOutcome(compare(static_cast<uint8_t>(200), static_cast<int8_t>(-56)), false, true, true, false, true, false),
                  "uint8 200 is larger than int8 -56");
    const char text[] = "abc";
    const char* same = "abc";
    check::expect(counter, compare(same, text).is_equal, "char texts compare by content");
    check::expect(counter, compare(same, "abd").is_not_equal, "different char texts are not equal");
    const char* missing = nullptr;
    check::expect(counter, compare(missing, missing).is_equal && compare(missing, same).is_not_equal, "null char texts");
}

struct RangeOutcome {
    bool is_open;
    bool is_closed;
    bool is_half_open;
    bool is_half_closed;
};

RangeOutcome checkRange(int value) {
    ki::RunContext context = makeContext();
    return RangeOutcome{
        ki::checkInOpenRange(context, NODE, value, 1, 3),
        ki::checkInClosedRange(context, NODE, value, 1, 3),
        ki::checkInHalfOpenRange(context, NODE, value, 1, 3),
        ki::checkInHalfClosedRange(context, NODE, value, 1, 3),
    };
}

bool isRange(const RangeOutcome& outcome, bool is_open, bool is_closed, bool is_half_open, bool is_half_closed) {
    return outcome.is_open == is_open && outcome.is_closed == is_closed && outcome.is_half_open == is_half_open &&
           outcome.is_half_closed == is_half_closed;
}

void checkRanges(check::Counter& counter) {
    check::expect(counter, isRange(checkRange(0), false, false, false, false), "0 is outside every range");
    check::expect(counter, isRange(checkRange(1), false, true, true, false), "1 is in closed and half open only");
    check::expect(counter, isRange(checkRange(2), true, true, true, true), "2 is in every range");
    check::expect(counter, isRange(checkRange(3), false, true, false, true), "3 is in closed and half closed only");
    check::expect(counter, isRange(checkRange(4), false, false, false, false), "4 is outside every range");
}

void checkNear(check::Counter& counter) {
    ki::RunContext context = makeContext();
    check::expect(counter, ki::checkNear(context, NODE, 3, 5, 2), "difference equal to delta is NEAR");
    check::expect(counter, !ki::checkStrictlyNear(context, NODE, 3, 5, 2), "difference equal to delta is not STRICTLY_NEAR");
    check::expect(counter, ki::checkStrictlyNear(context, NODE, 3, 5, 3), "difference below delta is STRICTLY_NEAR");
    check::expect(counter, ki::checkNear(context, NODE, uint32_t{3}, uint32_t{5}, uint32_t{2}), "unsigned 3 and 5 do not wrap");
    check::expect(counter, !ki::checkNear(context, NODE, uint32_t{3}, uint32_t{5}, uint32_t{1}), "unsigned difference 2 exceeds delta 1");
    check::expect(counter, ki::checkNear(context, NODE, 1.0, 1.25, 0.25), "double difference equal to delta is NEAR");
    check::expect(counter, !ki::checkStrictlyNear(context, NODE, 1.0, 1.25, 0.25), "double difference equal to delta is not STRICTLY_NEAR");
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    check::expect(counter, !ki::checkNear(context, NODE, not_a_number, 1.0, 10.0), "NaN actual fails NEAR");
    check::expect(counter, !ki::checkStrictlyNear(context, NODE, 1.0, not_a_number, 10.0), "NaN expected fails STRICTLY_NEAR");
    check::expect(counter, !ki::checkNear(context, NODE, 1.0, 1.0, not_a_number), "NaN delta fails NEAR");
    check::expect(counter, !ki::checkNear(context, NODE, 1, 1, -1), "negative delta fails");
    check::expect(counter, ki::checkNear(context, NODE, std::numeric_limits<int64_t>::min(), int64_t{0}, std::numeric_limits<uint64_t>::max()),
                  "int64 min to 0 fits in uint64 max");
}

void checkBooleans(check::Counter& counter) {
    ki::RunContext context = makeContext();
    check::expect(counter, ki::checkTrue(context, NODE, true), "TRUE(true) passes");
    check::expect(counter, !ki::checkTrue(context, NODE, false), "TRUE(false) fails");
    check::expect(counter, ki::checkFalse(context, NODE, false), "FALSE(false) passes");
    check::expect(counter, !ki::checkFalse(context, NODE, true), "FALSE(true) fails");
}

void checkFailureMarks(check::Counter& counter) {
    ki::RunContext passed = makeContext();
    ki::checkEqual(passed, NODE, 1, 1);
    check::expect(counter, !passed.has_test_failed && !passed.has_step_failed, "passing check leaves context clean");
    ki::RunContext failed = makeContext();
    ki::checkEqual(failed, NODE, 1, 2);
    check::expect(counter, failed.has_test_failed && failed.has_step_failed, "failing check marks test and step");
}

}

int main() {
    check::Counter counter{};
    checkComparisons(counter, 10, 11, 9, "int comparisons");
    checkComparisons(counter, uint64_t{10}, uint64_t{11}, uint64_t{9}, "uint64 comparisons");
    checkComparisons(counter, 1.5, 2.5, 0.5, "double comparisons");
    checkMixedComparisons(counter);
    checkRanges(counter);
    checkNear(counter);
    checkBooleans(counter);
    checkFailureMarks(counter);
    return check::finish(counter, "comparison_check");
}
