// UT-10: values are described by type and become text by fixed rules.
// UT-11: long strings are kept in the value buffer in full; a full buffer cuts them and the report says so.
// UT-75: formatValue follows the snprintf length and NUL rules.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"
#include "results_access.hpp"

#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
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

// 300 bytes: Korean (3 bytes each) and ASCII, the two strings differ only in the last character.
std::string makeLongText(char last) {
    std::string text;
    while (text.size() < 297) {
        text += text.size() % 2 == 0 ? "가" : "a";
    }
    text.resize(299, 'b');
    text += last;
    return text;
}

const std::string long_actual = makeLongText('1');
const std::string long_expected = makeLongText('2');

// 150 bytes of Korean.
std::string makeKoreanText() {
    std::string text;
    for (int index = 0; index < 50; ++index) {
        text += "한";
    }
    return text;
}

const std::string korean_text = makeKoreanText();

}

KT_TEST(UNIT_TEXT_BOOL, "bool 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "bool", false, true);
}

KT_TEST(UNIT_TEXT_INT, "int 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "int", -5, 1);
}

KT_TEST(UNIT_TEXT_UINT64, "uint64_t 최댓값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "uint64", std::numeric_limits<uint64_t>::max(), uint64_t{0});
}

KT_TEST(UNIT_TEXT_INT64_MIN, "int64_t 최솟값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "int64 min", std::numeric_limits<int64_t>::min(), int64_t{0});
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

KT_TEST(UNIT_TEXT_NULL_CHARACTER, "null char 포인터를 nullptr로 남긴다.")
{
    const char* text = nullptr;
    KT_CRITERIA_EQUAL(1, "null char pointer", text, "abd");
}

KT_TEST(UNIT_TEXT_VIEW, "문자열 뷰 값을 문자열로 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "string view", std::string_view{"view text"}, std::string_view{"other"});
}

KT_TEST(UNIT_TEXT_ENUM, "이름 없는 enum 값을 정수로 남긴다.")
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

KT_TEST(UNIT_TEXT_PASSED, "통과한 CRITERIA는 값을 남기지 않는다.")
{
    KT_CRITERIA_EQUAL(1, "passed", 1, 1);
}

KT_TEST(UNIT_TEXT_LONG, "끝 글자만 다른 300바이트 문자열을 끝까지 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "long", std::string_view{long_actual}, std::string_view{long_expected});
}

KT_TEST(UNIT_TEXT_KOREAN, "150바이트 한글 문자열을 남긴다.")
{
    KT_CRITERIA_EQUAL(1, "korean", std::string_view{korean_text}, "short");
}

namespace {

const kt::CriteriaResult* findCriteriaOf(const kt::Results& results, const char* id) {
    const kt::TestResult* test = check::findTest(results, id);
    if (test == nullptr || test->criteria_count != 1) {
        return nullptr;
    }
    return &results.criterias.pointer[test->first_criteria_index];
}

bool isActual(const kt::Results& results, const char* id, kt::ValueKind kind, const std::string& expected_text) {
    const kt::CriteriaResult* criteria = findCriteriaOf(results, id);
    if (criteria == nullptr) {
        return false;
    }
    const std::string text = check::formatted(criteria->actual);
    const bool is_same = criteria->actual.kind == kind && text == expected_text;
    if (!is_same) {
        std::printf("  %s kind=%d actual=[%s] expected=[%s]\n", id, static_cast<int>(criteria->actual.kind), text.c_str(), expected_text.c_str());
    }
    return is_same;
}

void checkDescriptions(check::Counter& counter, const kt::Results& results) {
    char pointer_text[64];
    std::snprintf(pointer_text, sizeof(pointer_text), "0x%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&pointed_value)));
    check::expect(counter, isActual(results, "UNIT_TEXT_BOOL", kt::ValueKind::IS_BOOLEAN, "false"), "bool");
    check::expect(counter, isActual(results, "UNIT_TEXT_INT", kt::ValueKind::IS_SIGNED, "-5"), "int");
    check::expect(counter, isActual(results, "UNIT_TEXT_UINT64", kt::ValueKind::IS_UNSIGNED, "18446744073709551615"), "uint64 max");
    check::expect(counter, isActual(results, "UNIT_TEXT_INT64_MIN", kt::ValueKind::IS_SIGNED, "-9223372036854775808"), "int64 min");
    check::expect(counter, isActual(results, "UNIT_TEXT_DOUBLE", kt::ValueKind::IS_FLOATING, "0.10000000000000001"), "double");
    check::expect(counter, isActual(results, "UNIT_TEXT_CHARACTER", kt::ValueKind::IS_TEXT, "\"abc\""), "char pointer");
    check::expect(counter, isActual(results, "UNIT_TEXT_NULL_CHARACTER", kt::ValueKind::IS_NULL_POINTER, "nullptr"), "null char pointer");
    check::expect(counter, isActual(results, "UNIT_TEXT_VIEW", kt::ValueKind::IS_TEXT, "\"view text\""), "string view");
    check::expect(counter, isActual(results, "UNIT_TEXT_ENUM", kt::ValueKind::IS_ENUM_SIGNED, "-3"), "enum without a name");
    check::expect(counter, isActual(results, "UNIT_TEXT_POINTER", kt::ValueKind::IS_POINTER, pointer_text), "pointer");
    check::expect(counter, isActual(results, "UNIT_TEXT_OPAQUE", kt::ValueKind::IS_OPAQUE, "<sizeof=24>"), "opaque struct");
    const kt::CriteriaResult* double_criteria = findCriteriaOf(results, "UNIT_TEXT_DOUBLE");
    check::expect(counter, double_criteria != nullptr && check::formatted(double_criteria->expected) == "0.20000000000000001",
                  "expected value is kept too");
    const kt::CriteriaResult* passed = findCriteriaOf(results, "UNIT_TEXT_PASSED");
    check::expect(counter, passed != nullptr && passed->actual.kind == kt::ValueKind::IS_EMPTY && passed->expected.kind == kt::ValueKind::IS_EMPTY &&
                               check::formatted(passed->actual).empty(),
                  "a passed criteria keeps no value");
    const char* numbers[] = {"-9223372036854775808", "18446744073709551615", "0.10000000000000001", "<sizeof=24>"};
    bool is_short = true;
    for (const char* number : numbers) {
        is_short = is_short && std::strlen(number) < kt::implementation::MAX_NUMBER_TEXT_LENGTH;
    }
    check::expect(counter, is_short, "number texts fit in MAX_NUMBER_TEXT_LENGTH");
}

void checkLongValue(check::Counter& counter, const kt::Results& results) {
    const kt::CriteriaResult* criteria = findCriteriaOf(results, "UNIT_TEXT_LONG");
    check::expect(counter, criteria != nullptr && check::isText(criteria->actual.text, long_actual.c_str()) && !criteria->actual.is_truncated,
                  "a 300 byte value is kept in full");
    check::expect(counter, criteria != nullptr && check::formatted(criteria->expected) == "\"" + long_expected + "\"",
                  "the expected value is kept up to the last character");
    check::expect(counter, !results.is_value_buffer_full, "the default buffer is not full");
}

// UT-11 step 2: a 64 byte buffer cuts the 150 byte value at a character boundary and the report says so.
void checkFullBuffer(check::Counter& counter) {
    const char filter_value[] = "UNIT_TEXT_KOREAN";
    kt::RunOptions options{};
    options.test_filter = kt::StringView{filter_value, std::strlen(filter_value)};
    options.value_buffer_bytes = 64;
    options.output_path = kt::StringView{"value_text.ktev", std::strlen("value_text.ktev")};
    const auto ran = kt::runTests(options);
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 1, "the Korean test fails as intended");
    const kt::Results results = kt::viewResults();
    const kt::CriteriaResult* criteria = findCriteriaOf(results, "UNIT_TEXT_KOREAN");
    const bool is_cut = criteria != nullptr && criteria->actual.is_truncated && criteria->actual.text.length <= 64 &&
                        criteria->actual.text.length % 3 == 0 && kt::implementation::isValidUtf8(criteria->actual.text);
    check::expect(counter, is_cut, "the kept value is at most 64 bytes and ends at a character boundary");
    const std::string text = criteria == nullptr ? std::string{} : check::formatted(criteria->actual);
    check::expect(counter, text.size() > 5 && text.compare(text.size() - 4, 4, "...\"") == 0, "the cut value ends with ...");
    check::expect(counter, results.is_value_buffer_full, "Results::is_value_buffer_full is set");

    const char report_path[] = "value_text_report.txt";
    const auto report = kt::implementation::openFile(kt::StringView{report_path, std::strlen(report_path)}, kt::implementation::FileMode::WRITE);
    if (report) {
        kt::implementation::writeReport(report.value, kt::implementation::accessRunner(), ran.value);
        kt::implementation::closeFile(report.value);
    }
    check::CapturedText captured{};
    check::readWholeFile("value_text_report.txt", captured);
    check::expect(counter, check::contains(captured, "NOTE value buffer full (64 bytes), raise RunOptions::value_buffer_bytes\n"),
                  "the report ends with the NOTE line");

    const std::vector<unsigned char> bytes = check::readFileBytes("value_text.ktev");
    check::EventReader reader;
    bool has_full_text = false;
    if (reader.feed(bytes.data(), bytes.size())) {
        for (const check::ItemEntry& entry : reader.model().criterias) {
            has_full_text = has_full_text || entry.actual == "\"" + korean_text + "\"";
        }
    }
    check::expect(counter, has_full_text, "the test file keeps the 150 byte value in full");

    options.output_path = kt::StringView{nullptr, 0};
    const auto again = kt::runTests(options);
    const kt::Results second = kt::viewResults();
    const kt::CriteriaResult* rerun = findCriteriaOf(second, "UNIT_TEXT_KOREAN");
    check::expect(counter, again.code == kt::ErrorCode::SUCCESS && rerun != nullptr && rerun->actual.text.length > 0,
                  "a second run starts at the beginning of the buffer");
}

// UT-75
void checkFormatRules(check::Counter& counter) {
    kt::CriteriaValue text{};
    text.kind = kt::ValueKind::IS_TEXT;
    text.text = kt::StringView{"abcdef", 6};
    kt::CriteriaValue number{};
    number.kind = kt::ValueKind::IS_SIGNED;
    const int64_t negative = -123;
    std::memcpy(&number.bits, &negative, sizeof(negative));
    const kt::CriteriaValue empty{};
    char buffer[16];
    std::memset(buffer, 'Z', sizeof(buffer));
    check::expect(counter, kt::formatValue(text, buffer, 0) == 8 && buffer[0] == 'Z', "capacity 0 writes nothing and returns the full length");
    check::expect(counter, kt::formatValue(text, buffer, 1) == 8 && buffer[0] == '\0', "capacity 1 writes only NUL");
    check::expect(counter, kt::formatValue(text, buffer, 4) == 8 && std::strcmp(buffer, "\"ab") == 0, "capacity 4 cuts the text");
    check::expect(counter, kt::formatValue(text, buffer, sizeof(buffer)) == 8 && std::strcmp(buffer, "\"abcdef\"") == 0, "large capacity");
    check::expect(counter, kt::formatValue(number, buffer, 4) == 4 && std::strcmp(buffer, "-12") == 0, "a number is cut the same way");
    check::expect(counter, kt::formatValue(number, buffer, sizeof(buffer)) == 4 && std::strcmp(buffer, "-123") == 0, "full number");
    check::expect(counter, kt::formatValue(empty, buffer, sizeof(buffer)) == 0 && buffer[0] == '\0', "an empty value is empty text");
}

}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 13, "all 13 value tests fail as intended");
    const kt::Results results = kt::viewResults();
    checkDescriptions(counter, results);
    checkLongValue(counter, results);
    checkFullBuffer(counter);
    checkFormatRules(counter);
    return check::finish(counter, "value_text_check");
}
