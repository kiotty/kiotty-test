#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdint>
#include <cstdio>
#include <limits>
#include <string_view>

namespace {

enum class Color : int16_t {
    RED = -3,
};

struct Opaque {
    char bytes[24];

    bool operator==(const Opaque&) const {
        return false;
    }
};

int pointed_value = 7;

}

KT_TEST(UNIT_TEXT_BOOL, "bool 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "bool", false, true);
}

KT_TEST(UNIT_TEXT_INT, "int 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "int", -42, 1);
}

KT_TEST(UNIT_TEXT_UINT64, "uint64_t 최댓값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "uint64", std::numeric_limits<uint64_t>::max(), uint64_t{0});
}

KT_TEST(UNIT_TEXT_DOUBLE, "double 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "double", 0.1, 0.2);
}

KT_TEST(UNIT_TEXT_CHARACTER, "char 포인터 값을 문자열로 남긴다.")
{
    const char* text = "abc";
    KT_CRITERIA_EQUAL(1, "char pointer", text, "abd");
}

KT_TEST(UNIT_TEXT_VIEW, "문자열 뷰 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "string view", std::string_view{"view text"}, std::string_view{"other"});
}

KT_TEST(UNIT_TEXT_ENUM, "enum 값을 문자열로 남긴다.")
{
    KT_CRITERIA_NOT_EQUAL(1, "enum", Color::RED, Color::RED);
}

KT_TEST(UNIT_TEXT_POINTER, "포인터 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "pointer", &pointed_value, static_cast<int*>(nullptr));
}

KT_TEST(UNIT_TEXT_OPAQUE, "출력 규칙이 없는 구조체를 크기로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "opaque", Opaque{}, Opaque{});
}

KT_TEST(UNIT_TEXT_LONG_ASCII, "100자 ASCII 문자열을 자른다.")
{
    const char* text = "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789";
    KT_CRITERIA_EQUAL(1, "long ascii", text, "short");
}

KT_TEST(UNIT_TEXT_LONG_KOREAN, "한글 30자 문자열을 자른다.")
{
    const char* text = "가나다라마바사아자차카타파하가나다라마바사아자차카타파하가나";
    KT_CRITERIA_EQUAL(1, "long korean", text, "short");
}

namespace {

const kt::CriteriaResult* findCriteriaOf(const kt::Results& results, const char* id) {
    const kt::TestResult* test = check::findTest(results, id);
    if (test == nullptr || test->criteria_count != 1) {
        return nullptr;
    }
    return &results.criterias.pointer[test->first_criteria_index];
}

bool isActual(const kt::Results& results, const char* id, const char* expected_text) {
    const kt::CriteriaResult* criteria = findCriteriaOf(results, id);
    if (criteria == nullptr) {
        return false;
    }
    const bool is_same = std::strcmp(criteria->actual.text, expected_text) == 0;
    if (!is_same) {
        std::printf("  %s actual=[%s] expected=[%s]\n", id, criteria->actual.text, expected_text);
    }
    return is_same && criteria->actual.length == std::strlen(expected_text);
}

void checkTruncated(check::Counter& counter, const kt::Results& results, const char* id) {
    const kt::CriteriaResult* criteria = findCriteriaOf(results, id);
    check::expect(counter, criteria != nullptr, id);
    if (criteria == nullptr) {
        return;
    }
    const kt::ValueText& actual = criteria->actual;
    const bool has_ellipsis = actual.length >= 3 && std::strcmp(actual.text + actual.length - 3, "...") == 0;
    check::expect(counter, actual.length < kt::MAX_VALUE_TEXT_LENGTH && actual.text[actual.length] == '\0', "truncated text fits in 64 bytes");
    check::expect(counter, has_ellipsis, "truncated text ends with ...");
    check::expect(counter, kt::implementation::isValidUtf8(kt::StringView{actual.text, actual.length}), "truncated text is valid UTF-8");
    check::expect(counter, actual.text[0] == '"', "truncated text starts with a quote");
}

}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 11, "all 11 tests fail as intended");
    const kt::Results results = kt::viewResults();
    char pointer_text[64];
    std::snprintf(pointer_text, sizeof(pointer_text), "0x%llx",
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&pointed_value)));
    char opaque_text[64];
    std::snprintf(opaque_text, sizeof(opaque_text), "<sizeof=%llu>", static_cast<unsigned long long>(sizeof(Opaque)));
    check::expect(counter, isActual(results, "UNIT_TEXT_BOOL", "false"), "bool");
    check::expect(counter, isActual(results, "UNIT_TEXT_INT", "-42"), "int");
    check::expect(counter, isActual(results, "UNIT_TEXT_UINT64", "18446744073709551615"), "uint64 max");
    check::expect(counter, isActual(results, "UNIT_TEXT_DOUBLE", "0.10000000000000001"), "double");
    check::expect(counter, isActual(results, "UNIT_TEXT_CHARACTER", "\"abc\""), "char pointer");
    check::expect(counter, isActual(results, "UNIT_TEXT_VIEW", "\"view text\""), "string view");
    check::expect(counter, isActual(results, "UNIT_TEXT_ENUM", "-3"), "enum");
    check::expect(counter, isActual(results, "UNIT_TEXT_POINTER", pointer_text), "pointer");
    check::expect(counter, isActual(results, "UNIT_TEXT_OPAQUE", opaque_text), "opaque struct");
    const kt::CriteriaResult* double_criteria = findCriteriaOf(results, "UNIT_TEXT_DOUBLE");
    check::expect(counter, double_criteria != nullptr && std::strcmp(double_criteria->expected.text, "0.20000000000000001") == 0,
                  "expected value is written too");
    checkTruncated(counter, results, "UNIT_TEXT_LONG_ASCII");
    checkTruncated(counter, results, "UNIT_TEXT_LONG_KOREAN");
    return check::finish(counter, "value_text_check");
}
