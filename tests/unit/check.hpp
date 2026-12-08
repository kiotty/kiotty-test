#pragma once

#include <cstdio>

namespace check {

struct Counter {
    int passed_count;
    int failed_count;
};

inline void expect(Counter& counter, bool is_satisfied, const char* description) {
    if (is_satisfied) {
        ++counter.passed_count;
        return;
    }
    ++counter.failed_count;
    std::printf("FAIL: %s\n", description);
}

inline int finish(const Counter& counter, const char* program_name) {
    std::printf("%s: %d passed, %d failed\n", program_name, counter.passed_count, counter.failed_count);
    return counter.failed_count == 0 ? 0 : 1;
}

}
