// Value recording (CR-012): long values, kept values, enum names and hexadecimal values, written like user tests.
#include "kiotty_test.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace st {

enum class StColor { RED = 1, BLUE = 2, GRAY = 3 };

// RED and BLUE have names; GRAY has none and is reported as a number.
const char* kt_enum_name(StColor color) {
    switch (color) {
    case StColor::RED:
        return "RED";
    case StColor::BLUE:
        return "BLUE";
    case StColor::GRAY:
        return nullptr;
    }
    return nullptr;
}

enum class StPlain { ONE = 1, TWO = 2 };

}

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

// 300 bytes: "가나" 49 times (294 bytes), then "abcde" and the last character.
std::string longText(char last) {
    std::string text;
    for (int index = 0; index < 49; ++index) {
        text += "가나";
    }
    text += "abcde";
    text += last;
    return text;
}

}

KT_TEST(ST_VALUE_LONG, "끝 글자만 다른 300 byte 값")
{
    const std::string actual = longText('1');
    const std::string expected = longText('2');
    KT_CRITERIA_EQUAL(1, "같다", std::string_view{actual}, std::string_view{expected});
}

KT_TEST(ST_REPORT_OID, "끝 글자만 다른 OID")
{
    const char* actual = "1.2.410.200001.1.11801.20261214.123456.789.1";
    KT_CRITERIA_EQUAL(1, "OID가 같다", actual, "1.2.410.200001.1.11801.20261214.123456.789.2");
}

KT_TEST(ST_KEEP_PASS, "통과한 값")
{
    KT_CRITERIA_NO_MORE_THAN(1, "20 이하다", read(12), 20);
}

KT_TEST(ST_KEEP_FAIL, "실패한 값")
{
    KT_CRITERIA_EQUAL(1, "4다", read(3), 4);
}

KT_TEST(ST_ENUM_NAMED, "이름 있는 enum")
{
    KT_CRITERIA_EQUAL(1, "BLUE다", st::StColor::RED, st::StColor::BLUE);
}

KT_TEST(ST_ENUM_PLAIN, "이름 함수 없는 enum")
{
    KT_CRITERIA_EQUAL(1, "TWO다", st::StPlain::ONE, st::StPlain::TWO);
}

KT_TEST(ST_ENUM_UNNAMED, "이름이 nullptr인 값")
{
    KT_CRITERIA_EQUAL(1, "RED다", st::StColor::GRAY, st::StColor::RED);
}

namespace {

const uint16_t tag = 0x0010;
const int minus_one = -1;

}

KT_TEST(ST_HEX_TAG, "16진수 태그")
{
    KT_CRITERIA_EQUAL(1, "0x20이다", kt::hex(tag), 0x0020);
}

KT_TEST(ST_HEX_NEGATIVE, "16진수 음수")
{
    KT_CRITERIA_EQUAL(1, "1이다", kt::hex(minus_one), 1);
}

KT_TEST(ST_HEX_ENUM, "16진수 enum")
{
    KT_CRITERIA_EQUAL(1, "BLUE다", kt::hex(st::StColor::RED), st::StColor::BLUE);
}

KT_TEST(ST_HEX_SAME, "형식은 판정을 바꾸지 않는다")
{
    KT_CRITERIA_EQUAL(1, "감싼 값", kt::hex(tag), 0x0010);
    KT_CRITERIA_EQUAL(2, "감싸지 않은 값", tag, 0x0010);
}
