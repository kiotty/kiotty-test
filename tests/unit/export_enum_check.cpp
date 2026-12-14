// UT-34: a program built only with an exported header (acme_test.hpp).
// Run without arguments it fails one comparison of an enum named by acme_enum_name; with --x it rejects the option.
#include "acme_test.hpp"

namespace palette {

enum class Color { RED = 1, BLUE = 2 };

const char* acme_enum_name(Color color) {
    return color == Color::RED ? "RED" : "BLUE";
}

}

ACME_TEST(UNIT_EXPORT_ENUM_01, "내보낸 헤더에서 enum 이름을 쓴다.")
{
    ACME_CRITERIA_EQUAL(1, "RED 와 BLUE", palette::Color::RED, palette::Color::BLUE);
}

int main(int argument_count, char** arguments) {
    return acme::run(argument_count, arguments);
}
