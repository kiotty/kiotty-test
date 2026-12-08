#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"

#include <cstdio>
#include <cstring>

#if defined(_WIN32)
#include <direct.h>
#include <wchar.h>
#else
#include <sys/stat.h>
#endif

KT_TEST(UNIT_KOREAN_PATH_01, "한글 경로에 기록한다.")
{
}

namespace {

void makeDirectory() {
#if defined(_WIN32)
    _wmkdir(L"결과");
#else
    mkdir("결과", 0755);
#endif
}

std::FILE* openWithoutLibrary() {
#if defined(_WIN32)
    std::FILE* handle = nullptr;
#if defined(_MSC_VER)
    if (_wfopen_s(&handle, L"결과/테스트.ktev", L"rb") != 0) {
        handle = nullptr;
    }
#else
    handle = _wfopen(L"결과/테스트.ktev", L"rb");
#endif
    return handle;
#else
    return std::fopen("결과/테스트.ktev", "rb");
#endif
}

}

int main(int, char** arguments) {
    check::Counter counter{};
    makeDirectory();
    char output_option[] = "--output";
    char output_path[] = "결과/테스트.ktev";
    char* run_arguments[] = {arguments[0], output_option, output_path};
    const int exit_code = kt::implementation::runProgram(3, run_arguments, stdout, stderr);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::ALL_PASSED), "kt::run with a Korean output path");
    std::FILE* handle = openWithoutLibrary();
    check::expect(counter, handle != nullptr, "the file exists under the Korean name (opened with the OS wide-character API)");
    if (handle != nullptr) {
        unsigned char magic[4] = {};
        const size_t read_length = std::fread(magic, 1, sizeof(magic), handle);
        std::fclose(handle);
        check::expect(counter, read_length == 4 && std::memcmp(magic, "KTEV", 4) == 0, "the file content is readable");
    }
    const std::vector<unsigned char> bytes = check::readFileBytes(output_path);
    check::EventReader reader;
    check::expect(counter, reader.feed(bytes.data(), bytes.size()) && reader.model().has_end, "the whole file reads through the UTF-8 path");
    return check::finish(counter, "korean_path_check");
}
