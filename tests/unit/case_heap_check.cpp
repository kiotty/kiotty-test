// UT-90: running 256 cases that call a scenario and record failed string values allocates nothing on the heap.
#include "kiotty_test.hpp"

#include "check.hpp"

#include <cstdlib>
#include <new>

namespace {

bool is_counting = false;
size_t allocation_count = 0;

}

void* operator new(std::size_t size) {
    if (is_counting) {
        ++allocation_count;
    }
    void* memory = std::malloc(size == 0 ? 1 : size);
    if (memory == nullptr) {
        std::abort();
    }
    return memory;
}

void operator delete(void* memory) noexcept {
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}

KT_TEST(HEAP_A_START_01, "Counting starts before the first case.") {
    allocation_count = 0;
    is_counting = true;
}

namespace {

struct Digit {
    const char* name;
    int value;
};

constexpr Digit DIGITS[] = {{"D0", 0}, {"D1", 1}, {"D2", 2}, {"D3", 3}};

}

KT_SCENARIO(Compare, int sum) {
    KT_STEP(1, "The scenario compares the sum.") {
    }
    KT_CRITERIA_NOT_EQUAL(1, "The sum is not 12.", sum, 12);
    KT_CRITERIA_EQUAL(2, "A text matches.", sum == 11 ? "eleven" : "same", "same");
}

KT_TEST_CASES(HEAP_CASES, "256 cases run without heap allocation.", (const Digit& first, DIGITS), (const Digit& second, DIGITS),
              (const Digit& third, DIGITS), (const Digit& fourth, DIGITS)) {
    KT_RUN_SCENARIO(1, Compare, first.value + second.value + third.value + fourth.value);
}

KT_TEST(HEAP_Z_END_01, "Counting ends after the last case.") {
    is_counting = false;
}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, static_cast<bool>(ran) && ran.value.total_count == 258 && ran.value.failed_count == 1 + 4, "256 cases ran, 5 fail");
    check::expect(counter, !is_counting && allocation_count == 0, "no heap allocation while tests run");
    std::printf("allocations while running: %zu\n", allocation_count);
    return check::finish(counter, "case_heap_check");
}
