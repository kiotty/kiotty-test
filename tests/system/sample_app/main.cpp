// A user's test program: several test files and one main that hands control to the runner.
#include "kiotty_test.hpp"

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
