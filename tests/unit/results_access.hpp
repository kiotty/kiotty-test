#pragma once

#include "kiotty_test.hpp"

#include <cstring>
#include <string>

namespace check {

inline bool isText(kt::StringView view, const char* text) {
    const size_t length = std::strlen(text);
    return view.length == length && (length == 0 || std::memcmp(view.pointer, text, length) == 0);
}

inline const kt::TestResult* findTest(const kt::Results& results, const char* id, kt::TestKind kind = kt::TestKind::TEST) {
    for (size_t index = 0; index < results.tests.length; ++index) {
        const kt::TestResult& test = results.tests.pointer[index];
        if (test.kind == kind && isText(test.id, id)) {
            return &test;
        }
    }
    return nullptr;
}

inline uint32_t findTestIndex(const kt::Results& results, const char* id, kt::TestKind kind = kt::TestKind::TEST) {
    const kt::TestResult* test = findTest(results, id, kind);
    return test == nullptr ? kt::INVALID_INDEX : static_cast<uint32_t>(test - results.tests.pointer);
}

inline bool isNumber(const kt::Number& number, uint32_t depth, uint32_t first, uint32_t second = 0, uint32_t third = 0, uint32_t fourth = 0) {
    const uint32_t values[kt::MAX_NUMBER_DEPTH] = {first, second, third, fourth};
    if (number.depth != depth) {
        return false;
    }
    for (uint32_t index = 0; index < depth; ++index) {
        if (number.values[index] != values[index]) {
            return false;
        }
    }
    return true;
}

}

namespace check {

struct CapturedText {
    char text[16384];
    size_t length;
};

inline bool readWholeFile(const char* path, CapturedText& captured) {
    const auto opened = kt::implementation::openFile(kt::StringView{path, std::strlen(path)}, kt::implementation::FileMode::READ);
    captured.length = 0;
    if (!opened) {
        return false;
    }
    captured.length = std::fread(captured.text, 1, sizeof(captured.text) - 1, opened.value);
    captured.text[captured.length] = '\0';
    kt::implementation::closeFile(opened.value);
    return true;
}

inline int runCaptured(int argument_count, char** arguments, const char* output_path, const char* error_path, CapturedText& output,
                       CapturedText& error) {
    namespace ki = kt::implementation;
    const auto output_file = ki::openFile(kt::StringView{output_path, std::strlen(output_path)}, ki::FileMode::WRITE);
    const auto error_file = ki::openFile(kt::StringView{error_path, std::strlen(error_path)}, ki::FileMode::WRITE);
    if (!output_file || !error_file) {
        ki::closeFile(output_file.value);
        ki::closeFile(error_file.value);
        return -1;
    }
    const int exit_code = ki::runProgram(argument_count, arguments, output_file.value, error_file.value);
    ki::closeFile(output_file.value);
    ki::closeFile(error_file.value);
    readWholeFile(output_path, output);
    readWholeFile(error_path, error);
    return exit_code;
}

inline std::string formatted(const kt::CriteriaValue& value) {
    std::string text(kt::formatValue(value, nullptr, 0), '\0');
    kt::formatValue(value, text.data(), text.size() + 1);
    return text;
}

inline bool contains(const CapturedText& captured, const char* text) {
    return std::strstr(captured.text, text) != nullptr;
}

inline size_t countLines(const CapturedText& captured) {
    size_t count = 0;
    for (size_t index = 0; index < captured.length; ++index) {
        count += captured.text[index] == '\n' ? 1 : 0;
    }
    return count;
}

}
