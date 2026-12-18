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

size_t readSize(const char* path) {
    return path[0] == 'e' ? 0u : 1024u;
}

struct Charset { const char* name; int code; };
constexpr Charset CHARSETS[] = {{"ISO_IR_6", 6}, {"ISO_IR_192", 192}};

}

KT_SCENARIO(OpenFile, const char* path, size_t size) {
    KT_STEP(1, "The file opens.") {
    }
    KT_CRITERIA_EQUAL(1, "The size matches.", readSize(path), size);
}

KT_TEST(UNIT_FILE_01, "An empty file opens.") { KT_RUN_SCENARIO(1, OpenFile, "empty.bin", size_t{0}); }

KT_TEST_CASES(UNIT_TEXT_01, "Each charset decodes the name.", (const Charset& charset, CHARSETS)) {
    KT_CRITERIA_LARGER_THAN(1, "The charset code is positive.", charset.code, 0);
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
    check::expect(counter, results.tests.length == 8 && results.suites.length == 1 && results.case_groups.length == 1 && results.scenarios.length == 1,
                  "8 tests (2 of them cases), 1 suite, 1 case group and 1 scenario");
    check::expect(counter, check::findTest(results, "UNIT_TEXT_01[ISO_IR_192]") != nullptr, "case id of the guide example");
#if defined(KIOTTY_HEADER_PATH)
    check::CapturedText* header = new check::CapturedText{};
    std::FILE* file = nullptr;
    const auto opened = kt::implementation::openFile(kt::StringView{KIOTTY_HEADER_PATH, std::strlen(KIOTTY_HEADER_PATH)}, kt::implementation::FileMode::READ);
    file = opened.value;
    if (file != nullptr) {
        header->length = std::fread(header->text, 1, sizeof(header->text) - 1, file);
        header->text[header->length] = '\0';
        kt::implementation::closeFile(file);
    }
    const char* const sentences[] = {
        "Never write a macro that expands to test bodies.",
        "Put shared steps in a scenario, and inputs that only change",
        "give each axis its own table, at most 4 axes",
        "to drop the",
        "When most rows need different steps, write separate IDs",
        "Step and criteria descriptions are fixed text and cannot show a parameter",
    };
    for (const char* sentence : sentences) {
        check::expect(counter, check::contains(*header, sentence), sentence);
    }
    delete header;
#endif
    return check::finish(counter, "guide_example_check");
}
