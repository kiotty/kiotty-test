// A user's program that dies inside STEP 2, as a crash or a kill would end it.
#include "kiotty_test.hpp"

#include <cstdlib>

KT_TEST(ST_ABORT, "STEP 2에서 프로세스가 끝난다.")
{
    KT_STEP(1, "준비한다.") {
    }
    KT_STEP(2, "여기서 끝난다.") {
        std::abort();
    }
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
