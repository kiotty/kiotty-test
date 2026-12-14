// UT-32: a 300 byte string comparison fails; the JNI failure message must carry both values in full.
#include "kiotty_test.hpp"

#include <string_view>

namespace {

// 299 'x' and a different last character.
constexpr char LONG_ACTUAL[] =
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx1";
constexpr char LONG_EXPECTED[] =
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx2";
static_assert(sizeof(LONG_ACTUAL) == 301 && sizeof(LONG_EXPECTED) == 301, "300 bytes each");

}

KT_TEST(UNIT_LONG_01, "300바이트 문자열 비교로 실패한다.")
{
    const std::string_view actual{LONG_ACTUAL, 300};
    const std::string_view expected{LONG_EXPECTED, 300};
    KT_CRITERIA_EQUAL(1, "끝 글자가 다르다.", actual, expected);
}
