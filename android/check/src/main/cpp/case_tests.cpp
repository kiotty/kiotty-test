// UT-32: case IDs reach list(), and a failed scenario case reaches run() with its SCENARIO line.
#include "kiotty_test.hpp"

namespace {

struct Letter {
    const char* name;
    int value;
};

constexpr Letter JNI_LETTERS[] = {{"A", 1}, {"B", 2}};

}

KT_SCENARIO(Probe, int value) {
    KT_STEP(1, "The probe reads the value.") {
    }
    KT_CRITERIA_EQUAL(1, "The value is 1.", value, 1);
}

KT_TEST_CASES(JNI_CASES, "Each letter is probed.", (const Letter& letter, JNI_LETTERS)) {
    KT_RUN_SCENARIO(1, Probe, letter.value);
}
