#include <jni.h>

#include "kiotty_test.hpp"

#include <cstring>

extern "C" JNIEXPORT jint JNICALL Java_dev_kiotty_check_ReportProbe_report(JNIEnv* environment, jclass, jstring path) {
    namespace ki = ::kt::implementation;
    const char* text = environment->GetStringUTFChars(path, nullptr);
    if (text == nullptr) {
        return -1;
    }
    const auto opened = ki::openFile(::kt::StringView{text, std::strlen(text)}, ki::FileMode::WRITE);
    environment->ReleaseStringUTFChars(path, text);
    if (!opened) {
        return -1;
    }
    char program_name[] = "kiotty_check";
    char* arguments[] = {program_name};
    const int exit_code = ki::runProgram(1, arguments, opened.value, opened.value);
    ki::closeFile(opened.value);
    return exit_code;
}
