#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdint>

namespace {

struct Parser {
    uint32_t count() const {
        return 0;
    }
};

struct Database {
    int handle;

    uint32_t query(const char*) const {
        return 1;
    }
};

enum class Color { RED = 1, BLUE = 2 };

const char* kt_enum_name(Color color) {
    return color == Color::RED ? "RED" : nullptr;
}

uint16_t readStatus() {
    return 0x10u;
}

}

KT_TEST(UNIT_VALUE_01, "Values are reported in hexadecimal and by name.")
{
    const uint16_t status = readStatus();
    KT_CRITERIA_EQUAL(1, "The status register has the ready bit.", kt::hex(status), 0x10u);
    KT_CRITERIA_EQUAL(2, "The light is red.", Color::RED, Color::RED);
}

KT_TEST(UNIT_PARSER_01, "The parser reads an empty file as zero entries.")
{
    Parser parser{};
    KT_STEP(1, "The parser opens the file.") {
    }
    KT_STEP(2, 1, "The parser counts the entries.") {
        KT_CRITERIA_EQUAL(1, "The entry count is zero.", parser.count(), 0u);
    }
}

KT_TEST_DECLARE(UNIT_DB_01, Database);

KT_TEST(UNIT_DB_02, "A query returns one row.")
{
    auto database = KT_PRE_CONDITION(UNIT_DB_01);
    KT_CHECK_PRECONDITION(1, database);
    KT_CRITERIA_EQUAL(1, "One row is returned.", database.value().query("SELECT 1"), 1u);
}

KT_TEST(UNIT_DB_01, "The database opens.", Database)
{
    KT_SUCCESS(Database{7});
}

KT_POST_CONDITION(UNIT_DB_01, "The database closes.")
{
}

KT_SUITE(PARSER_SUITE, "UNIT_PARSER_*", "UNIT_LEXER_??");

int main(int argument_count, char** arguments) {
    check::Counter counter{};
    check::expect(counter, kt::run(argument_count, arguments) == 0, "the guide examples compile and pass");
    const kt::Results results = kt::viewResults();
    check::expect(counter, results.tests.length == 5 && results.suites.length == 1, "5 tests and 1 suite");
    return check::finish(counter, "guide_example_check");
}
