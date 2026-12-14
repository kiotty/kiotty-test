// UT-71: kt::hex changes only how a value is written, not how it is judged.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "results_access.hpp"

#include <cstdint>
#include <limits>
#include <string>

namespace {

enum class Color { RED = 1, BLUE = 2 };

const char* kt_enum_name(Color color) {
    return color == Color::RED ? "RED" : "BLUE";
}

const uint16_t SIXTEEN = 0x0010u;
const int MINUS_ONE = -1;
const int64_t INT64_LOWEST = std::numeric_limits<int64_t>::min();
const uint64_t UINT64_HIGHEST = std::numeric_limits<uint64_t>::max();
const uint8_t ZERO = 0u;

}

KT_TEST(UNIT_HEX_U16, "uint16_t") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(SIXTEEN), uint16_t{0}); }
KT_TEST(UNIT_DEC_U16, "uint16_t") { KT_CRITERIA_EQUAL(1, "dec", SIXTEEN, uint16_t{0}); }
KT_TEST(UNIT_HEX_INT, "int") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(MINUS_ONE), 0); }
KT_TEST(UNIT_DEC_INT, "int") { KT_CRITERIA_EQUAL(1, "dec", MINUS_ONE, 0); }
KT_TEST(UNIT_HEX_I64, "int64_t") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(INT64_LOWEST), int64_t{0}); }
KT_TEST(UNIT_DEC_I64, "int64_t") { KT_CRITERIA_EQUAL(1, "dec", INT64_LOWEST, int64_t{0}); }
KT_TEST(UNIT_HEX_U64, "uint64_t") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(UINT64_HIGHEST), uint64_t{0}); }
KT_TEST(UNIT_DEC_U64, "uint64_t") { KT_CRITERIA_EQUAL(1, "dec", UINT64_HIGHEST, uint64_t{0}); }
KT_TEST(UNIT_HEX_U8, "uint8_t") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(ZERO), uint8_t{1}); }
KT_TEST(UNIT_DEC_U8, "uint8_t") { KT_CRITERIA_EQUAL(1, "dec", ZERO, uint8_t{1}); }
KT_TEST(UNIT_HEX_ENUM, "enum") { KT_CRITERIA_EQUAL(1, "hex", kt::hex(Color::RED), Color::BLUE); }
KT_TEST(UNIT_DEC_ENUM, "enum") { KT_CRITERIA_EQUAL(1, "dec", Color::RED, Color::BLUE); }

KT_TEST(UNIT_HEX_SAME, "감싼 값도 같은 값과 같다고 판정한다.")
{
    KT_CRITERIA_EQUAL(1, "u16", kt::hex(SIXTEEN), uint16_t{0x10});
    KT_CRITERIA_EQUAL(2, "int", kt::hex(MINUS_ONE), -1);
    KT_CRITERIA_EQUAL(3, "i64", kt::hex(INT64_LOWEST), INT64_LOWEST);
    KT_CRITERIA_EQUAL(4, "u64", kt::hex(UINT64_HIGHEST), UINT64_HIGHEST);
    KT_CRITERIA_EQUAL(5, "u8", kt::hex(ZERO), uint8_t{0});
    KT_CRITERIA_EQUAL(6, "enum", kt::hex(Color::RED), Color::RED);
    KT_CRITERIA_SMALLER_THAN(7, "order", kt::hex(MINUS_ONE), 0);
    KT_CRITERIA_IN_CLOSED_RANGE(8, "range", kt::hex(SIXTEEN), 0x0f, 0x11);
}

namespace {

struct Pair {
    const char* hex_id;
    const char* decimal_id;
    const char* hex_text;
    const char* decimal_text;
    const char* expected_text;
};

const Pair PAIRS[] = {
    {"UNIT_HEX_U16", "UNIT_DEC_U16", "0x10", "16", "0"},
    {"UNIT_HEX_INT", "UNIT_DEC_INT", "0xffffffff", "-1", "0"},
    {"UNIT_HEX_I64", "UNIT_DEC_I64", "0x8000000000000000", "-9223372036854775808", "0"},
    {"UNIT_HEX_U64", "UNIT_DEC_U64", "0xffffffffffffffff", "18446744073709551615", "0"},
    {"UNIT_HEX_U8", "UNIT_DEC_U8", "0x0", "0", "1"},
    {"UNIT_HEX_ENUM", "UNIT_DEC_ENUM", "RED(0x1)", "RED(1)", "BLUE(2)"},
};

const kt::CriteriaResult* firstCriteria(const kt::Results& results, const char* id) {
    const kt::TestResult* test = check::findTest(results, id);
    return test == nullptr ? nullptr : &results.criterias.pointer[test->first_criteria_index];
}

}

int main() {
    check::Counter counter{};
    const auto ran = kt::runTests(kt::RunOptions{});
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 12 && ran.value.passed_count == 1,
                  "12 comparisons fail and the same value comparisons pass");
    const kt::Results results = kt::viewResults();
    for (const Pair& pair : PAIRS) {
        const kt::CriteriaResult* hex = firstCriteria(results, pair.hex_id);
        const kt::CriteriaResult* decimal = firstCriteria(results, pair.decimal_id);
        if (hex == nullptr || decimal == nullptr) {
            check::expect(counter, false, pair.hex_id);
            continue;
        }
        const std::string hex_text = check::formatted(hex->actual);
        const std::string decimal_text = check::formatted(decimal->actual);
        const bool is_text = hex_text == pair.hex_text && decimal_text == pair.decimal_text && check::formatted(hex->expected) == pair.expected_text;
        if (!is_text) {
            std::printf("  %s hex=[%s] decimal=[%s] expected=[%s]\n", pair.hex_id, hex_text.c_str(), decimal_text.c_str(),
                        check::formatted(hex->expected).c_str());
        }
        check::expect(counter, is_text, "the wrapped value is hexadecimal, the other side stays decimal");
        check::expect(counter, hex->status == decimal->status && hex->actual.base == kt::NumberBase::IS_HEXADECIMAL &&
                                   decimal->actual.base == kt::NumberBase::IS_DECIMAL,
                      "wrapped and plain comparisons are judged the same");
    }
    return check::finish(counter, "hex_check");
}
