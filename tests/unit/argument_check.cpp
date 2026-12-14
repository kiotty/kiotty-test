#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstring>

int argument_body_count = 0;

KT_TEST(UNIT_ARGUMENT_01, "인자 검사용 테스트다.")
{
    ++argument_body_count;
}

namespace {

char program_name[] = "argument_check";
char filter_option[] = "--filter";
char suite_option[] = "--suite";
char unknown_option[] = "--x";
char keep_values_option[] = "--keep-values";
char empty_argument[] = "";
char broken_argument[] = "--filter\xC0\xAF";
char longest_argument[kt::implementation::MAX_ARGUMENT_LENGTH + 1];
char too_long_argument[kt::implementation::MAX_ARGUMENT_LENGTH + 2];

int runWith(char** arguments, int argument_count, check::CapturedText& error) {
    check::CapturedText output{};
    return check::runCaptured(argument_count, arguments, "argument_output.txt", "argument_error.txt", output, error);
}

void expectRejected(check::Counter& counter, char** arguments, int argument_count, const char* description) {
    check::CapturedText error{};
    const int before = argument_body_count;
    const int exit_code = runWith(arguments, argument_count, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::NOT_RUN), description);
    check::expect(counter, argument_body_count == before, "rejected arguments run no test");
    check::expect(counter, check::countLines(error) == 1 && check::contains(error, "kiotty-test: invalid argument at position "),
                  "rejected arguments write one reason line");
}

}

int main() {
    check::Counter counter{};
    std::memset(longest_argument, 'Z', kt::implementation::MAX_ARGUMENT_LENGTH);
    std::memset(too_long_argument, 'Z', kt::implementation::MAX_ARGUMENT_LENGTH + 1);

    char* accepted[] = {program_name, filter_option, longest_argument};
    check::CapturedText error{};
    check::expect(counter, runWith(accepted, 3, error) == static_cast<int>(kt::ExitCode::ALL_PASSED), "4096 byte argument is accepted");
    check::expect(counter, error.length == 0, "accepted argument writes no error");

    char* keep_values[] = {program_name, keep_values_option};
    check::expect(counter, runWith(keep_values, 2, error) == static_cast<int>(kt::ExitCode::ALL_PASSED) && error.length == 0,
                  "--keep-values without a value is accepted");

    char* empty[] = {program_name, empty_argument};
    expectRejected(counter, empty, 2, "empty argument");
    char* too_long[] = {program_name, filter_option, too_long_argument};
    expectRejected(counter, too_long, 3, "4097 byte argument");
    char* broken[] = {program_name, broken_argument};
    expectRejected(counter, broken, 2, "invalid UTF-8 argument");
    char* unknown[] = {program_name, unknown_option};
    expectRejected(counter, unknown, 2, "unknown option --x");
    char* missing_value[] = {program_name, suite_option};
    expectRejected(counter, missing_value, 2, "--suite without value");

    char* plain[] = {program_name};
    check::expect(counter, runWith(plain, 1, error) == static_cast<int>(kt::ExitCode::ALL_PASSED) && argument_body_count == 2,
                  "--keep-values and no argument each run the test once");
    return check::finish(counter, "argument_check");
}
