// UT-73: --output makes the missing parent folders of the file.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>

int directory_body_count = 0;

KT_TEST(UNIT_DIRECTORY_01, "폴더 만들기 검사용 테스트다.")
{
    ++directory_body_count;
}

namespace {

namespace fs = std::filesystem;

constexpr const char* WORK = "directory_check_work";

bool isFile(const std::string& path) {
    std::error_code error;
    return fs::is_regular_file(fs::u8path(path), error);
}

int runWith(const std::string& path, check::CapturedText& error) {
    char program[] = "directory_check";
    char output_option[] = "--output";
    std::string argument = path;
    char* arguments[] = {program, output_option, argument.data()};
    check::CapturedText output{};
    return check::runCaptured(3, arguments, "directory_output.txt", "directory_error.txt", output, error);
}

void expectWritten(check::Counter& counter, const std::string& path, const char* description) {
    check::CapturedText error{};
    const int before = directory_body_count;
    const int exit_code = runWith(path, error);
    const bool is_written = exit_code == static_cast<int>(kt::ExitCode::ALL_PASSED) && directory_body_count == before + 1 && isFile(path);
    if (!is_written) {
        std::printf("  %s: exit=%d error=[%s]\n", path.c_str(), exit_code, error.text);
    }
    check::expect(counter, is_written, description);
}

void expectRefused(check::Counter& counter, const std::string& path, const char* description) {
    check::CapturedText error{};
    const int before = directory_body_count;
    const int exit_code = runWith(path, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::NOT_RUN) && directory_body_count == before, description);
    check::expect(counter, check::countLines(error) == 1 && check::contains(error, "kiotty-test: cannot open output file"),
                  "one reason line on the error stream");
}

}

int main() {
    check::Counter counter{};
    std::error_code error;
    fs::remove_all(WORK, error);
    fs::create_directory(WORK, error);
    const std::string work = WORK;

    expectWritten(counter, work + "/out/a/b/run.ktf", "1. missing folders are made");
    expectWritten(counter, work + "/out/a/b/run2.ktf", "2. existing folders are used as they are");

    const std::string blocker = work + "/file";
    kt::implementation::closeFile(
        kt::implementation::openFile(kt::StringView{blocker.c_str(), blocker.size()}, kt::implementation::FileMode::WRITE).value);
    expectRefused(counter, work + "/file/run.ktf", "3. a file in the way stops the run");

    const std::string current = "directory_check_plain.ktf";
    std::remove(current.c_str());
    expectWritten(counter, current, "4. a path without a separator writes to the current folder");

    // 5. A path longer than the argument limit goes through the API, where the folder cannot be made.
    const std::string too_long = work + "/" + std::string(kt::implementation::MAX_ARGUMENT_LENGTH + 1 - work.size() - 1 - 4, 'x') + "/run";
    kt::RunOptions options{};
    options.output_path = kt::StringView{too_long.c_str(), too_long.size()};
    const int before = directory_body_count;
    const auto ran = kt::runTests(options);
    check::expect(counter, too_long.size() == kt::implementation::MAX_ARGUMENT_LENGTH + 1 && ran.code == kt::ErrorCode::FILE_OPEN_FAILED &&
                               directory_body_count == before,
                  "5. a 4097 byte path is FILE_OPEN_FAILED and runs nothing");

#if defined(_WIN32)
    expectWritten(counter, work + "\\out\\c\\run.ktf", "6. backslash separators");
#endif
    const std::string absolute = fs::absolute(fs::path(WORK), error).u8string() + "/abs/d/run.ktf";
    expectWritten(counter, absolute, "6. an absolute path (drive letter on Windows)");
    return check::finish(counter, "directory_check");
}
