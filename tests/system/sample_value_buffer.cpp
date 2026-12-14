// A user's test program whose failed values do not fit in the default 1 MiB value buffer (ST-21, CR-012).
#include "kiotty_test.hpp"

#include <string>
#include <string_view>

namespace {

// 600 KiB of 'v' and a different last character: two of them are more than 1 MiB.
std::string bigText(char last) {
    std::string text(600u * 1024u - 1u, 'v');
    text += last;
    return text;
}

}

KT_TEST(ST_BUFFER_FULL, "값 버퍼를 넘는 비교")
{
    const std::string actual = bigText('1');
    const std::string expected = bigText('2');
    KT_CRITERIA_EQUAL(1, "같다", std::string_view{actual}, std::string_view{expected});
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
