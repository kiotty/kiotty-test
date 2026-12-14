// UT-70: an enum with kt_enum_name is reported by name, others by number.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"
#include "results_access.hpp"

#include <cstdint>
#include <cstring>
#include <string>

namespace palette {

enum class Color { RED = 1, BLUE = 2, GRAY = 3 };

const char* kt_enum_name(Color color) {
    switch (color) {
    case Color::RED:
        return "RED";
    case Color::BLUE:
        return "BLUE";
    case Color::GRAY:
        return nullptr;
    }
    return nullptr;
}

}

enum class Plain : int8_t { A = -1, B = 0 };

enum class Switch { OFF = 0, ON = 1 };

const char* kt_enum_name(Switch value) {
    return value == Switch::ON ? "ON" : "OFF";
}

KT_TEST(UNIT_ENUM_NAMED, "이름 있는 enum 두 개를 비교한다.")
{
    KT_CRITERIA_EQUAL(1, "RED 와 BLUE", palette::Color::RED, palette::Color::BLUE);
}

KT_TEST(UNIT_ENUM_UNNAMED_VALUE, "이름이 nullptr 인 값을 비교한다.")
{
    KT_CRITERIA_EQUAL(1, "GRAY 와 RED", palette::Color::GRAY, palette::Color::RED);
}

KT_TEST(UNIT_ENUM_PLAIN, "kt_enum_name 이 없는 enum 을 비교한다.")
{
    KT_CRITERIA_EQUAL(1, "A 와 B", Plain::A, Plain::B);
}

KT_TEST(UNIT_ENUM_GLOBAL, "전역 namespace 의 enum 을 비교한다.")
{
    KT_CRITERIA_EQUAL(1, "ON 과 OFF", Switch::ON, Switch::OFF);
}

namespace {

constexpr const char* OUTPUT_PATH = "enum_name.ktev";

struct Expected {
    const char* id;
    kt::ValueKind kind;
    const char* actual;
    const char* expected;
};

const Expected EXPECTED[] = {
    {"UNIT_ENUM_NAMED", kt::ValueKind::IS_ENUM_SIGNED, "RED(1)", "BLUE(2)"},
    {"UNIT_ENUM_UNNAMED_VALUE", kt::ValueKind::IS_ENUM_SIGNED, "3", "RED(1)"},
    {"UNIT_ENUM_PLAIN", kt::ValueKind::IS_ENUM_SIGNED, "-1", "0"},
    {"UNIT_ENUM_GLOBAL", kt::ValueKind::IS_ENUM_SIGNED, "ON(1)", "OFF(0)"},
};

}

int main(int, char** arguments) {
    check::Counter counter{};
    char output_option[] = "--output";
    char output_path[] = "enum_name.ktev";
    char* run_arguments[] = {arguments[0], output_option, output_path};
    check::CapturedText report{};
    check::CapturedText error{};
    const int exit_code = check::runCaptured(3, run_arguments, "enum_name_report.txt", "enum_name_error.txt", report, error);
    check::expect(counter, exit_code == static_cast<int>(kt::ExitCode::SOME_FAILED), "all four tests fail as intended");

    const kt::Results results = kt::viewResults();
    const std::vector<unsigned char> bytes = check::readFileBytes(OUTPUT_PATH);
    check::EventReader reader;
    check::expect(counter, reader.feed(bytes.data(), bytes.size()) && reader.model().has_end, "the test file reads");
    for (const Expected& expected : EXPECTED) {
        const kt::TestResult* test = check::findTest(results, expected.id);
        if (test == nullptr) {
            check::expect(counter, false, expected.id);
            continue;
        }
        const kt::CriteriaResult& criteria = results.criterias.pointer[test->first_criteria_index];
        const std::string actual = check::formatted(criteria.actual);
        const std::string expected_text = check::formatted(criteria.expected);
        const bool is_text = actual == expected.actual && expected_text == expected.expected && criteria.actual.kind == expected.kind;
        if (!is_text) {
            std::printf("  %s actual=[%s] expected=[%s]\n", expected.id, actual.c_str(), expected_text.c_str());
        }
        check::expect(counter, is_text, "formatValue after the run gives the expected text");
        const std::string line = std::string{" expected="} + expected.expected + " actual=" + expected.actual + "\n";
        check::expect(counter, check::contains(report, line.c_str()), "the report has the same text");
        const check::ItemEntry& entry = reader.model().criterias[test->first_criteria_index];
        check::expect(counter, entry.actual == expected.actual && entry.expected == expected.expected, "the test file has the same text");
    }
    const kt::TestResult* named = check::findTest(results, "UNIT_ENUM_NAMED");
    if (named != nullptr) {
        const kt::CriteriaResult& criteria = results.criterias.pointer[named->first_criteria_index];
        check::expect(counter, criteria.actual.enum_name == palette::kt_enum_name(palette::Color::RED) &&
                                   criteria.expected.enum_name == palette::kt_enum_name(palette::Color::BLUE),
                      "enum_name is the pointer kt_enum_name returned (not a copy)");
    }
    const kt::TestResult* plain = check::findTest(results, "UNIT_ENUM_PLAIN");
    check::expect(counter, plain != nullptr && results.criterias.pointer[plain->first_criteria_index].actual.enum_name == nullptr,
                  "an enum without kt_enum_name has no name");
    return check::finish(counter, "enum_name_check");
}
