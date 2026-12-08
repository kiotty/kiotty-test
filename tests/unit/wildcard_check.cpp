#include "kiotty_test.hpp"

#include "check.hpp"

#include <cstring>

namespace {

bool isMatch(const char* pattern, const char* text) {
    return kt::implementation::matchWildcard(kt::StringView{pattern, std::strlen(pattern)}, kt::StringView{text, std::strlen(text)});
}

}

int main() {
    check::Counter counter{};
    check::expect(counter, isMatch("*", ""), "* matches empty");
    check::expect(counter, isMatch("UNIT_*", "UNIT_A"), "UNIT_* matches UNIT_A");
    check::expect(counter, isMatch("U?IT_A", "UNIT_A"), "U?IT_A matches UNIT_A");
    check::expect(counter, isMatch("*_A*_B", "X_AY_AZ_B"), "*_A*_B matches X_AY_AZ_B with backtracking");
    check::expect(counter, !isMatch("UNIT_*", "TEST_A"), "UNIT_* does not match TEST_A");
    check::expect(counter, !isMatch("", "A"), "empty pattern does not match A");
    check::expect(counter, isMatch("", ""), "empty pattern matches empty");
    check::expect(counter, !isMatch("?", ""), "? needs one character");
    check::expect(counter, isMatch("**A**", "A"), "repeated stars");
    check::expect(counter, !isMatch("*A", "AB"), "trailing literal must end the text");
    return check::finish(counter, "wildcard_check");
}
