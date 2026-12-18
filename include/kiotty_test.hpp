#pragma once

// kiotty-test: a C++17 single header test library. The version is written only in README.md of the repository.
//
// ============================================================================================================
// How to write tests (read this before generating test code)
// ============================================================================================================
//
// Program
//     int main(int argument_count, char** arguments) { return kt::run(argument_count, arguments); }
//     Options: --list | --suite NAME | --filter PATTERN | --output PATH (event file for the viewer; missing
//     directories are created) | --keep-values (the event file keeps the values of passed criteria too).
//     Exit code 0: all passed, 1: some failed, 2: not run (bad option, unknown suite, more than 63 suites,
//     cyclic pre condition, more than 4096 cases, output file cannot be opened). The report on stdout is made for AI readers:
//     the first line is "RESULT total= passed= failed=" and every failed test gets one short block.
//
// Test
//     KT_TEST(UNIT_PARSER_01, "The parser reads an empty file as zero entries.") { ... }
//     - The ID is a C++ identifier, not a string. Use <SCOPE>_<SUBJECT>_<NN>. Each ID exists once in the program.
//     - Write the summary as one sentence whose subject, object and verb are clear.
//       If one sentence gets long, write two short sentences instead.
//     - Write summaries, step and criteria descriptions in the same language as the project's documents.
//
// Step and criteria
//     KT_STEP(1, "The parser opens the file.") { ... }          numbers: 1 to 4 levels, e.g. KT_STEP(2, 1, "...")
//     KT_CRITERIA_EQUAL(1, "The entry count is zero.", parser.count(), 0u);
//     - A step describes one action. A criteria describes one expected fact. Keep both short.
//     - Criteria numbers are the criteria's own numbers; they do not repeat the step number.
//     - Declare values used after a step outside the step block; the block is a normal C++ scope.
//     - A failed criteria or pre condition ends the test immediately (return from the test body).
//     - Comparisons: EQUAL, NOT_EQUAL, LARGER_THAN, SMALLER_THAN, NO_LESS_THAN, NO_MORE_THAN (actual, expected).
//       Ranges: IN_OPEN_RANGE, IN_CLOSED_RANGE, IN_HALF_OPEN_RANGE, IN_HALF_CLOSED_RANGE (actual, low, high).
//       Nearness: NEAR (difference <= delta), STRICTLY_NEAR (difference < delta) (actual, expected, delta).
//     - Use KT_CRITERIA_TRUE / KT_CRITERIA_FALSE only for a value that is already a bool, such as is_open().
//       Write KT_CRITERIA_EQUAL(1, "...", size, 3u), not KT_CRITERIA_TRUE(1, "...", size == 3): only the first
//       one can report the actual value when it fails.
//     - Integers of different signedness compare by value. char pointers and char arrays compare by content.
//
// Values in the report
//     - A failed criteria reports its values in full. Strings are kept in a value buffer of 1 MiB per run; if it
//       fills up, values are cut and the report ends with a NOTE line (raise RunOptions::value_buffer_bytes).
//     - Wrap an integer or enum value with kt::hex to report it in hexadecimal; the comparison does not change:
//       KT_CRITERIA_EQUAL(1, "The status register has the ready bit.", kt::hex(status), 0x10u);
//     - To report an enum value by name, define kt_enum_name in the namespace of the enum. It must return a string
//       that lives until the program ends (a string literal), or nullptr for an unnamed value:
//       const char* kt_enum_name(Color color) { return color == Color::RED ? "RED" : nullptr; }   -> RED(1)
//     - Do not compare whole structs: a failed struct comparison reports only <sizeof=N>. Write one criteria per
//       member instead, e.g. one for family_name and one for given_name.
//
// Environment, pre condition and post condition
//     KT_TEST(UNIT_DB_01, "The database opens.", Database) { KT_SUCCESS(Database{...}); }
//     KT_TEST(UNIT_DB_02, "A query returns one row.") {
//         auto database = KT_PRE_CONDITION(UNIT_DB_01);
//         KT_CHECK_PRECONDITION(1, database);
//         KT_CRITERIA_EQUAL(1, "One row is returned.", database.value().query("..."), 1u);
//     }
//     KT_POST_CONDITION(UNIT_DB_01, "The database closes.") { ... }
//     - A test that names an environment type must end with KT_SUCCESS(value). It owns nothing afterwards.
//     - The runner runs UNIT_DB_01 before its users, once, and keeps the value until every test ended.
//     - Refer to a test defined below or in another file after KT_TEST_DECLARE(ID, Type); at file scope.
//     - A post condition runs after every direct and indirect user of its target. It is skipped (and failed)
//       when the target failed.
//     - Call value() only after KT_CHECK_PRECONDITION passed.
//
// Scenario and cases
//     Never write a macro that expands to test bodies. Put shared steps in a scenario, and inputs that only change
//     in a table.
//     KT_SCENARIO(OpenFile, const char* path, size_t size) {
//         KT_STEP(1, "The file opens.") { ... }
//         KT_CRITERIA_EQUAL(1, "The size matches.", readSize(path), size);
//     }
//     KT_TEST(UNIT_FILE_01, "An empty file opens.") { KT_RUN_SCENARIO(1, OpenFile, "empty.bin", size_t{0}); }
//     - A scenario is defined above its callers in the same file. Its items are numbered under the call number:
//       STEP 1 of the call above is STEP 1.1, so numbers inside a scenario have 1 to 3 levels.
//     - A failed scenario ends the caller. A scenario does not call a scenario and does not use KT_SUCCESS.
//     struct Charset { const char* name; int code; };      every row type has a const char* name member
//     constexpr Charset CHARSETS[] = {{"ISO_IR_6", 6}, {"ISO_IR_192", 192}};
//     KT_TEST_CASES(UNIT_TEXT_01, "Each charset decodes the name.", (const Charset& charset, CHARSETS)) { ... }
//     - Each case is one test with the ID UNIT_TEXT_01[ISO_IR_6]. --filter and suites match these IDs.
//     - For combinations, give each axis its own table, at most 4 axes: (const A& a, AS), (const B& b, BS).
//       Write KT_TEST_CASES_IF(ID, "...", isValid, ...) with constexpr bool isValid(const A&, const B&) to drop the
//       combinations that make no sense.
//     - When most rows need different steps, write separate IDs instead of branching on the row.
//     - Step and criteria descriptions are fixed text and cannot show a parameter; the case ID tells the row.
//
// Suite
//     KT_SUITE(PARSER_SUITE, "UNIT_PARSER_*", "UNIT_LEXER_??");   at most 63 suites; same names are merged.
//
// Android
//     In one .cpp of the test shared library:  #define KT_ENABLE_JNI  then  #include "kiotty_test.hpp".
//     In Kotlin:  @RunWith(KiottyTestRunner::class) @KiottyLibrary("library_name") class NativeTests
//
// Limits
//     - Tests run on one thread. Do not call kt::run or kt::runTests from inside a test.
//     - Definitions inside a statement discarded by `if constexpr` are not collected. Use a normal `if`.
//     - Each shared library or executable collects only its own definitions.
//     - The library throws no exceptions. When exceptions are enabled, an exception from a test fails it.
//     - tools/export_header.sh and .ps1 rename KT_/kt to your prefix so that two copies can live in one program.
// ============================================================================================================

#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include <sys/stat.h>
#include <sys/types.h>
#if defined(_WIN32)
#include <direct.h>
#endif

#if defined(KT_ENABLE_JNI)
#include <jni.h>
#endif

namespace kt {

constexpr uint32_t MAX_NUMBER_DEPTH{4};
constexpr uint32_t MAX_SUITE_COUNT{63};
constexpr uint32_t INVALID_INDEX{0xFFFFFFFFu};
constexpr uint32_t MAX_CASE_AXIS_COUNT{4};
constexpr uint16_t INVALID_ROW{0xFFFFu};
constexpr uint32_t DEFAULT_MAX_CASE_COUNT{4096};

enum class ErrorCode : int32_t {
    SUCCESS = 0,
    INVALID_ARGUMENT = 1,
    UNKNOWN_SUITE = 2,
    TOO_MANY_SUITES = 3,
    CYCLIC_PRECONDITION = 4,
    FILE_OPEN_FAILED = 5,
    FILE_WRITE_FAILED = 6,
    TOO_MANY_CASES = 7,
};

enum class ExitCode : int32_t {
    ALL_PASSED = 0,
    SOME_FAILED = 1,
    NOT_RUN = 2,
};

enum class TestKind : uint8_t {
    TEST = 0,
    POST_CONDITION = 1,
};

enum class TestStatus : uint8_t {
    NOT_RUN = 0,
    RUNNING = 1,
    SUCCESS = 2,
    FAIL = 3,
};

enum class StepStatus : uint8_t {
    TO_DO = 0,
    DOING = 1,
    SUCCESS = 2,
    FAIL = 3,
};

enum class CriteriaStatus : uint8_t {
    PENDING = 0,
    SUCCESS = 1,
    FAIL = 2,
};

enum class CriteriaType : uint8_t {
    IS_TRUE = 0,
    IS_FALSE = 1,
    IS_EQUAL = 2,
    IS_NOT_EQUAL = 3,
    IS_LARGER_THAN = 4,
    IS_SMALLER_THAN = 5,
    IS_NO_LESS_THAN = 6,
    IS_NO_MORE_THAN = 7,
    IN_OPEN_RANGE = 8,
    IN_CLOSED_RANGE = 9,
    IN_HALF_OPEN_RANGE = 10,
    IN_HALF_CLOSED_RANGE = 11,
    IS_NEAR = 12,
    IS_STRICTLY_NEAR = 13,
};

template <typename Value, typename Code>
struct Result {
    Value value;
    Code code;

    explicit operator bool() const { return code == Code{}; }
};

template <typename Value>
struct Span {
    const Value* pointer;
    size_t length;
};

using StringView = Span<char>;

struct Number {
    uint32_t values[MAX_NUMBER_DEPTH];
    uint8_t depth;
    uint8_t _padding[3];
};
static_assert(sizeof(Number) == 20, "unexpected padding");

enum class ValueKind : uint8_t {
    IS_EMPTY = 0,
    IS_SIGNED = 1,
    IS_UNSIGNED = 2,
    IS_FLOATING = 3,
    IS_BOOLEAN = 4,
    IS_NULL_POINTER = 5,
    IS_POINTER = 6,
    IS_ENUM_SIGNED = 7,
    IS_ENUM_UNSIGNED = 8,
    IS_TEXT = 9,
    IS_OPAQUE = 10,
};

enum class NumberBase : uint8_t {
    IS_DECIMAL = 0,
    IS_HEXADECIMAL = 1,
};

// A recorded criteria value keeps the value and its output rule, not text. formatValue makes the text.
// IS_TEXT points into the runner's value buffer; enum_name is the pointer returned by kt_enum_name.
struct CriteriaValue {
    StringView text;
    const char* enum_name;
    uint64_t bits;
    uint32_t byte_size;
    ValueKind kind;
    NumberBase base;
    bool is_truncated;
};

template <typename Value>
struct Hex {
    Value value;
};

// Records an integer or enum value in hexadecimal. The comparison uses the wrapped value unchanged.
template <typename Value>
constexpr Hex<Value> hex(Value value) {
    static_assert((std::is_integral_v<Value> && !std::is_same_v<Value, bool>) || std::is_enum_v<Value>,
                  "kt::hex takes an integer or an enum value");
    return Hex<Value>{value};
}

struct SourceLocation {
    StringView file;
    uint32_t line;
};

struct TestResult {
    SourceLocation location;
    StringView id;
    StringView summary;
    uint64_t suite_mask;
    uint32_t target_test_index;
    uint32_t first_pre_condition_index;
    uint32_t pre_condition_count;
    uint32_t first_step_index;
    uint32_t step_count;
    uint32_t first_criteria_index;
    uint32_t criteria_count;
    uint32_t case_group_index;
    uint16_t axis_value_indices[MAX_CASE_AXIS_COUNT];
    TestKind kind;
    TestStatus status;
};

// A case group (KT_TEST_CASES) is defined once and becomes case_count tests at first_test_index.
struct CaseGroupResult {
    SourceLocation location;
    StringView id;
    StringView summary;
    uint32_t axis_count;
    StringView axis_names[MAX_CASE_AXIS_COUNT];
    Span<StringView> axis_values[MAX_CASE_AXIS_COUNT];
    uint32_t first_test_index;
    uint32_t case_count;
    uint32_t excluded_count;
};

// One KT_RUN_SCENARIO of one test. location is the KT_SCENARIO, call_location the KT_RUN_SCENARIO.
struct ScenarioResult {
    SourceLocation location;
    SourceLocation call_location;
    StringView name;
    Number number;
    uint32_t test_index;
};

struct PreConditionResult {
    Number number;
    uint32_t test_index;
    uint32_t target_test_index;
    uint32_t parent_index;
    uint32_t scenario_index;
    CriteriaStatus status;
};

struct StepResult {
    SourceLocation location;
    StringView description;
    Number number;
    uint32_t test_index;
    uint32_t parent_index;
    uint32_t scenario_index;
    StepStatus status;
};

struct CriteriaResult {
    CriteriaValue actual;
    CriteriaValue expected;
    CriteriaValue expected2;
    CriteriaValue delta;
    SourceLocation location;
    StringView description;
    Number number;
    uint32_t test_index;
    uint32_t step_index;
    uint32_t parent_index;
    uint32_t scenario_index;
    CriteriaType type;
    CriteriaStatus status;
};

struct SuiteResult {
    StringView name;
    uint32_t suite_index;
};

struct Results {
    Span<TestResult> tests;
    Span<PreConditionResult> pre_conditions;
    Span<StepResult> steps;
    Span<CriteriaResult> criterias;
    Span<SuiteResult> suites;
    Span<CaseGroupResult> case_groups;
    Span<ScenarioResult> scenarios;
    bool is_value_buffer_full;
};

constexpr uint32_t DEFAULT_VALUE_BUFFER_BYTES{1024u * 1024u};

struct RunOptions {
    StringView suite_name;
    StringView test_filter;
    StringView output_path;
    bool keep_values;
    uint32_t value_buffer_bytes;
    uint32_t max_case_count;
};

struct RunSummary {
    uint32_t total_count;
    uint32_t passed_count;
    uint32_t failed_count;
};

inline int run(int argument_count, char** arguments);
inline Result<RunSummary, ErrorCode> runTests(const RunOptions& options);
inline Result<Results, ErrorCode> listTests(const RunOptions& options);
inline Results viewResults();
inline size_t formatValue(const CriteriaValue& value, char* buffer, size_t capacity);

namespace file {

constexpr char MAGIC[4]{'K', 'T', 'E', 'V'};
constexpr uint16_t FORMAT_VERSION{2};
constexpr uint32_t RECORD_ALIGNMENT{8};

enum class RecordKind : uint16_t {
    BEGIN_RUN = 1,
    DEFINE_TEST = 2,
    DEFINE_PRE_CONDITION = 3,
    DEFINE_STEP = 4,
    DEFINE_CRITERIA = 5,
    DEFINE_SUITE = 6,
    CHANGE_TEST_STATUS = 7,
    CHANGE_PRE_CONDITION_STATUS = 8,
    CHANGE_STEP_STATUS = 9,
    CHANGE_CRITERIA_STATUS = 10,
    END_RUN = 11,
    DEFINE_CASE_GROUP = 12,
    DEFINE_SCENARIO = 13,
};

struct FileHeader {
    char magic[4];
    uint16_t format_version;
    uint16_t record_header_length;
};
static_assert(sizeof(FileHeader) == 8, "unexpected padding");

struct RecordHeader {
    uint32_t record_length;
    RecordKind kind;
    uint16_t _reserved;
};
static_assert(sizeof(RecordHeader) == 8, "unexpected padding");

struct BeginRunBody {
    uint64_t started_at_milliseconds;
    uint32_t test_count;
    uint32_t suite_count;
};
static_assert(sizeof(BeginRunBody) == 16, "unexpected padding");

struct DefineTestBody {
    uint64_t suite_mask;
    uint32_t test_index;
    uint32_t target_test_index;
    uint32_t line;
    TestKind kind;
    uint8_t _padding[3];
    uint32_t case_group_index;
    uint16_t axis_value_indices[MAX_CASE_AXIS_COUNT];
    uint32_t _padding2;
};
static_assert(sizeof(DefineTestBody) == 40, "unexpected padding");

struct DefinePreConditionBody {
    Number number;
    uint32_t pre_condition_index;
    uint32_t test_index;
    uint32_t target_test_index;
    uint32_t parent_index;
    uint32_t scenario_index;
};
static_assert(sizeof(DefinePreConditionBody) == 40, "unexpected padding");

struct DefineStepBody {
    Number number;
    uint32_t step_index;
    uint32_t test_index;
    uint32_t parent_index;
    uint32_t line;
    uint32_t scenario_index;
};
static_assert(sizeof(DefineStepBody) == 40, "unexpected padding");

struct DefineCriteriaBody {
    Number number;
    uint32_t criteria_index;
    uint32_t test_index;
    uint32_t parent_index;
    uint32_t line;
    CriteriaType type;
    uint8_t _padding[3];
    uint32_t scenario_index;
    uint32_t _padding2;
};
static_assert(sizeof(DefineCriteriaBody) == 48, "unexpected padding");

// Followed by id, summary, file, axis_count axis names, then the value names of axis 1, axis 2, ...
struct DefineCaseGroupBody {
    uint32_t case_group_index;
    uint32_t first_test_index;
    uint32_t case_count;
    uint32_t excluded_count;
    uint32_t line;
    uint32_t axis_count;
    uint16_t axis_value_counts[MAX_CASE_AXIS_COUNT];
};
static_assert(sizeof(DefineCaseGroupBody) == 32, "unexpected padding");

// Followed by name, file, call_file.
struct DefineScenarioBody {
    uint32_t scenario_index;
    uint32_t test_index;
    uint32_t number;
    uint32_t line;
    uint32_t call_line;
    uint32_t _padding;
};
static_assert(sizeof(DefineScenarioBody) == 24, "unexpected padding");

struct DefineSuiteBody {
    uint32_t suite_index;
    uint32_t _padding;
};
static_assert(sizeof(DefineSuiteBody) == 8, "unexpected padding");

struct ChangeStatusBody {
    uint32_t index;
    uint8_t status;
    uint8_t _padding[3];
};
static_assert(sizeof(ChangeStatusBody) == 8, "unexpected padding");

struct ChangeCriteriaStatusBody {
    uint32_t criteria_index;
    uint32_t step_index;
    CriteriaStatus status;
    uint8_t _padding[7];
};
static_assert(sizeof(ChangeCriteriaStatusBody) == 16, "unexpected padding");

struct EndRunBody {
    uint32_t passed_count;
    uint32_t failed_count;
    ExitCode exit_code;
    uint32_t _padding;
};
static_assert(sizeof(EndRunBody) == 16, "unexpected padding");

}

namespace implementation {

enum class DefinitionKind : uint8_t {
    TEST = 0,
    POST_CONDITION = 1,
    PRE_CONDITION = 2,
    STEP = 3,
    CRITERIA = 4,
    SUITE = 5,
    SCENARIO = 6,
    SCENARIO_CALL = 7,
    CASE_GROUP = 8,
};

struct RunContext;
using TestBody = void (*)(RunContext&);

// One axis of a case group: a constexpr table whose rows have a name. row_name reads the name of a row.
struct CaseAxis {
    const char* name;
    uint32_t row_count;
    const char* (*row_name)(uint32_t row);
};

// valid is nullptr for KT_TEST_CASES; for KT_TEST_CASES_IF it gets one row number per axis.
struct CaseAxes {
    uint32_t axis_count;
    CaseAxis axes[MAX_CASE_AXIS_COUNT];
    bool (*valid)(const uint16_t* rows);
};

struct Definition {
    const char* id;
    const char* text;
    const char* file;
    const Definition* owner;
    const Definition* target;
    const char* const* patterns;
    const CaseAxes* cases;
    TestBody body;
    uint32_t numbers[MAX_NUMBER_DEPTH];
    uint32_t pattern_count;
    uint32_t line;
    CriteriaType criteria_type;
    DefinitionKind kind;
    uint8_t depth;
    bool has_environment;
};

using DefinitionSlot = const Definition* volatile;

constexpr Definition defineAt(DefinitionKind kind, const Definition* owner, const char* file, uint32_t line) {
    Definition definition{};
    definition.kind = kind;
    definition.owner = owner;
    definition.file = file;
    definition.line = line;
    return definition;
}

constexpr Definition nameTest(Definition definition, const char* id, const char* text, const Definition* target, TestBody body,
                              bool has_environment) {
    definition.id = id;
    definition.has_environment = has_environment;
    definition.text = text;
    definition.target = target;
    definition.body = body;
    return definition;
}

constexpr Definition nameScenario(Definition definition, const char* id) {
    definition.id = id;
    return definition;
}

// A KT_RUN_SCENARIO node: target is the scenario, the number is the one level put in front of its items.
constexpr Definition nameScenarioCall(Definition definition, const Definition* scenario, uint32_t number) {
    definition.target = scenario;
    definition.depth = 1;
    definition.numbers[0] = number;
    return definition;
}

constexpr Definition nameCaseGroup(Definition definition, const char* id, const char* text, TestBody body, const CaseAxes* cases) {
    definition.id = id;
    definition.text = text;
    definition.body = body;
    definition.cases = cases;
    return definition;
}

constexpr bool isCaseNameCharacter(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') ||
           character == '_';
}

constexpr bool isSameCaseName(const char* left, const char* right) {
    size_t index = 0;
    while (left[index] != '\0' && left[index] == right[index]) {
        ++index;
    }
    return left[index] == right[index];
}

// Checked by static_assert in KT_TEST_CASES. Reading .name fails to compile when the row type has no name member.
template <typename Row, size_t ROW_COUNT>
constexpr bool areCaseNamesValid(const Row (&rows)[ROW_COUNT]) {
    for (size_t row = 0; row < ROW_COUNT; ++row) {
        const char* name = rows[row].name;
        if (name == nullptr || name[0] == '\0') {
            return false;
        }
        for (size_t index = 0; name[index] != '\0'; ++index) {
            if (!isCaseNameCharacter(name[index])) {
                return false;
            }
        }
    }
    return true;
}

template <typename Row, size_t ROW_COUNT>
constexpr bool areCaseNamesUnique(const Row (&rows)[ROW_COUNT]) {
    for (size_t row = 0; row < ROW_COUNT; ++row) {
        for (size_t other = row + 1; other < ROW_COUNT; ++other) {
            if (isSameCaseName(rows[row].name, rows[other].name)) {
                return false;
            }
        }
    }
    return true;
}

template <typename Row, size_t ROW_COUNT>
constexpr uint32_t countCaseRows(const Row (&)[ROW_COUNT]) {
    static_assert(ROW_COUNT > 0 && ROW_COUNT < INVALID_ROW, "KT_TEST_CASES: a table needs 1 to 65534 rows");
    return static_cast<uint32_t>(ROW_COUNT);
}

template <size_t PATTERN_COUNT>
constexpr Definition nameSuite(Definition definition, const char* id, const char* const (&patterns)[PATTERN_COUNT]) {
    definition.id = id;
    definition.patterns = patterns;
    definition.pattern_count = static_cast<uint32_t>(PATTERN_COUNT);
    return definition;
}

constexpr Definition numberDefinition(Definition definition, CriteriaType type, uint32_t first, const char* text) {
    definition.criteria_type = type;
    definition.depth = 1;
    definition.numbers[0] = first;
    definition.text = text;
    return definition;
}

constexpr Definition numberDefinition(Definition definition, CriteriaType type, uint32_t first, uint32_t second, const char* text) {
    definition = numberDefinition(definition, type, first, text);
    definition.depth = 2;
    definition.numbers[1] = second;
    return definition;
}

constexpr Definition numberDefinition(Definition definition, CriteriaType type, uint32_t first, uint32_t second, uint32_t third, const char* text) {
    definition = numberDefinition(definition, type, first, second, text);
    definition.depth = 3;
    definition.numbers[2] = third;
    return definition;
}

constexpr Definition numberDefinition(Definition definition, CriteriaType type, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth, const char* text) {
    definition = numberDefinition(definition, type, first, second, third, text);
    definition.depth = 4;
    definition.numbers[3] = fourth;
    return definition;
}

template <typename Environment>
constexpr Definition numberPreCondition(Definition definition, uint32_t first, const Environment&) {
    definition.depth = 1;
    definition.numbers[0] = first;
    definition.target = Environment::TARGET;
    return definition;
}

template <typename Environment>
constexpr Definition numberPreCondition(Definition definition, uint32_t first, uint32_t second, const Environment& environment) {
    definition = numberPreCondition(definition, first, environment);
    definition.depth = 2;
    definition.numbers[1] = second;
    return definition;
}

template <typename Environment>
constexpr Definition numberPreCondition(Definition definition, uint32_t first, uint32_t second, uint32_t third, const Environment& environment) {
    definition = numberPreCondition(definition, first, second, environment);
    definition.depth = 3;
    definition.numbers[2] = third;
    return definition;
}

template <typename Environment>
constexpr Definition numberPreCondition(Definition definition, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth, const Environment& environment) {
    definition = numberPreCondition(definition, first, second, third, environment);
    definition.depth = 4;
    definition.numbers[3] = fourth;
    return definition;
}

template <typename Environment> bool isSatisfied(uint32_t, const Environment& environment) { return environment.is_satisfied; }
template <typename Environment> bool isSatisfied(uint32_t, uint32_t, const Environment& environment) { return environment.is_satisfied; }
template <typename Environment> bool isSatisfied(uint32_t, uint32_t, uint32_t, const Environment& environment) { return environment.is_satisfied; }
template <typename Environment> bool isSatisfied(uint32_t, uint32_t, uint32_t, uint32_t, const Environment& environment) { return environment.is_satisfied; }

// Slots of all translation units are merged into one section. PE linkers sort "$a" < "$m" < "$z", so the two
// marker variables bound the slots. ELF and Mach-O linkers provide start and end symbols for the section instead.
// The bounds are read through volatile so that the optimizer cannot assume they belong to unrelated objects.
#if defined(_MSC_VER)
#pragma section("kt_meta$a", read, write)
#pragma section("kt_meta$m", read, write)
#pragma section("kt_meta$z", read, write)
#define KT_SECTION __declspec(allocate("kt_meta$m"))
#elif defined(_WIN32)
#define KT_SECTION __attribute__((section("kt_meta$m"), used))
#elif defined(__APPLE__) && defined(__clang__)
// AddressSanitizer on Mach-O pads globals of named sections with redzones; walking the section would read them.
#define KT_SECTION __attribute__((section("__DATA,kt_meta"), used, no_sanitize("address")))
#elif defined(__APPLE__)
#define KT_SECTION __attribute__((section("__DATA,kt_meta"), used))
#else
#define KT_SECTION __attribute__((section("kt_meta"), used, retain))
#endif

// Linker garbage collection and whole program optimization (MSVC /GL) drop a slot that no code refers to.
// Every root slot therefore gets a static initializer that reads it through volatile; the read cannot be removed,
// so the slot stays referenced. It reads one pointer and does not depend on other static objects.
inline bool isSlotKept(const DefinitionSlot& slot) {
    const Definition* definition = slot;
    return definition != nullptr;
}

// clang and MSVC do not emit function local statics inside branches they prove dead, while template
// instantiation happens before that decision. GCC ignores section attributes on template members, so GCC keeps
// function local statics instead (see KT_SLOT).
template <const Definition* DEFINITION>
struct SlotOf {
    KT_SECTION static inline DefinitionSlot slot = DEFINITION;
    static inline const bool is_kept = isSlotKept(slot);

    static DefinitionSlot& keep() {
        static_cast<void>(is_kept);
        return slot;
    }
};

#if defined(_MSC_VER)
__declspec(allocate("kt_meta$a")) inline DefinitionSlot kt_section_first = nullptr;
__declspec(allocate("kt_meta$z")) inline DefinitionSlot kt_section_last = nullptr;
inline Span<DefinitionSlot> findDefinitionSlots() {
    const DefinitionSlot* volatile first = &kt_section_first;
    const DefinitionSlot* volatile last = &kt_section_last;
    return Span<DefinitionSlot>{first + 1, static_cast<size_t>(last - (first + 1))};
}
#elif defined(_WIN32)
__attribute__((section("kt_meta$a"), used)) inline DefinitionSlot kt_section_first = nullptr;
__attribute__((section("kt_meta$z"), used)) inline DefinitionSlot kt_section_last = nullptr;
inline Span<DefinitionSlot> findDefinitionSlots() {
    const DefinitionSlot* volatile first = &kt_section_first;
    const DefinitionSlot* volatile last = &kt_section_last;
    return Span<DefinitionSlot>{first + 1, static_cast<size_t>(last - (first + 1))};
}
#elif defined(__APPLE__)
extern "C" DefinitionSlot kt_section_begin[] __asm("section$start$__DATA$kt_meta");
extern "C" DefinitionSlot kt_section_end[] __asm("section$end$__DATA$kt_meta");
inline Span<DefinitionSlot> findDefinitionSlots() {
    const DefinitionSlot* volatile first = kt_section_begin;
    const DefinitionSlot* volatile last = kt_section_end;
    return Span<DefinitionSlot>{first, static_cast<size_t>(last - first)};
}
#elif defined(__ELF__)
extern "C" DefinitionSlot __start_kt_meta[] __attribute__((weak));
extern "C" DefinitionSlot __stop_kt_meta[] __attribute__((weak));
inline Span<DefinitionSlot> findDefinitionSlots() {
    const DefinitionSlot* volatile first = __start_kt_meta;
    const DefinitionSlot* volatile last = __stop_kt_meta;
    if (first == nullptr || last == nullptr) {
        return Span<DefinitionSlot>{nullptr, 0};
    }
    return Span<DefinitionSlot>{first, static_cast<size_t>(last - first)};
}
#else
#error "kiotty-test supports Windows, Linux, macOS and Android only"
#endif

inline const Definition* readDefinitionSlot(Span<DefinitionSlot> slots, size_t index) {
    if (index >= slots.length) {
        return nullptr;
    }
    return slots.pointer[index];
}

constexpr uint32_t MAX_PATH_LENGTH{4096};
constexpr uint32_t INVALID_CODE_POINT{0xFFFFFFFFu};

struct DecodedCodePoint {
    uint32_t code_point;
    uint32_t length;
};

inline DecodedCodePoint decodeUtf8(StringView text, size_t offset) {
    const DecodedCodePoint invalid{INVALID_CODE_POINT, 0};
    if (offset >= text.length) {
        return invalid;
    }
    const auto lead = static_cast<uint8_t>(text.pointer[offset]);
    if (lead < 0x80u) {
        return DecodedCodePoint{lead, 1};
    }
    uint32_t length = 0;
    uint32_t code_point = 0;
    uint32_t minimum = 0;
    if ((lead & 0xE0u) == 0xC0u) {
        length = 2;
        code_point = lead & 0x1Fu;
        minimum = 0x80u;
    } else if ((lead & 0xF0u) == 0xE0u) {
        length = 3;
        code_point = lead & 0x0Fu;
        minimum = 0x800u;
    } else if ((lead & 0xF8u) == 0xF0u) {
        length = 4;
        code_point = lead & 0x07u;
        minimum = 0x10000u;
    } else {
        return invalid;
    }
    if (text.length - offset < length) {
        return invalid;
    }
    for (uint32_t index = 1; index < length; ++index) {
        const auto next = static_cast<uint8_t>(text.pointer[offset + index]);
        if ((next & 0xC0u) != 0x80u) {
            return invalid;
        }
        code_point = (code_point << 6) | (next & 0x3Fu);
    }
    const bool is_surrogate = code_point >= 0xD800u && code_point <= 0xDFFFu;
    if (code_point < minimum || code_point > 0x10FFFFu || is_surrogate) {
        return invalid;
    }
    return DecodedCodePoint{code_point, length};
}

inline bool isValidUtf8(StringView text) {
    size_t offset = 0;
    while (offset < text.length) {
        const DecodedCodePoint decoded = decodeUtf8(text, offset);
        if (decoded.length == 0) {
            return false;
        }
        offset += decoded.length;
    }
    return true;
}

enum class FileMode : uint8_t {
    READ = 0,
    WRITE = 1,
};

// Windows fopen interprets the path in the ANSI code page, so the UTF-8 path is converted to UTF-16 here without
// including windows.h, whose macros would leak into every test file.
#if defined(_WIN32)
// A UTF-8 path of at most MAX_PATH_LENGTH bytes needs at most MAX_PATH_LENGTH UTF-16 units.
inline bool convertToWidePath(StringView path, wchar_t (&wide_path)[MAX_PATH_LENGTH + 1]) {
    if (path.length == 0 || path.length > MAX_PATH_LENGTH) {
        return false;
    }
    size_t wide_length = 0;
    size_t offset = 0;
    while (offset < path.length) {
        const DecodedCodePoint decoded = decodeUtf8(path, offset);
        if (decoded.length == 0 || decoded.code_point == 0) {
            return false;
        }
        offset += decoded.length;
        if (decoded.code_point >= 0x10000u) {
            const uint32_t shifted = decoded.code_point - 0x10000u;
            wide_path[wide_length++] = static_cast<wchar_t>(0xD800u + (shifted >> 10));
            wide_path[wide_length++] = static_cast<wchar_t>(0xDC00u + (shifted & 0x3FFu));
        } else {
            wide_path[wide_length++] = static_cast<wchar_t>(decoded.code_point);
        }
    }
    wide_path[wide_length] = L'\0';
    return true;
}

inline bool isSeparator(char character) {
    return character == '/' || character == '\\';
}

inline bool isDirectory(StringView path) {
    wchar_t wide_path[MAX_PATH_LENGTH + 1];
    struct _stat64 information {};
    return convertToWidePath(path, wide_path) && _wstat64(wide_path, &information) == 0 && (information.st_mode & _S_IFMT) == _S_IFDIR;
}

inline bool makeDirectory(StringView path) {
    wchar_t wide_path[MAX_PATH_LENGTH + 1];
    return convertToWidePath(path, wide_path) && _wmkdir(wide_path) == 0;
}

// Skips a drive letter (C:) or the server and share of a UNC path (\\server\share), which cannot be created.
inline size_t findCreatableStart(StringView path) {
    if (path.length >= 2 && path.pointer[1] == ':') {
        return 2;
    }
    if (path.length >= 2 && isSeparator(path.pointer[0]) && isSeparator(path.pointer[1])) {
        size_t offset = 2;
        uint32_t separator_count = 0;
        while (offset < path.length && separator_count < 2) {
            if (isSeparator(path.pointer[offset])) {
                ++separator_count;
            }
            ++offset;
        }
        return offset;
    }
    return 0;
}

inline Result<std::FILE*, ErrorCode> openFile(StringView path, FileMode mode) {
    const Result<std::FILE*, ErrorCode> failure{nullptr, ErrorCode::FILE_OPEN_FAILED};
    wchar_t wide_path[MAX_PATH_LENGTH + 1];
    if (!convertToWidePath(path, wide_path)) {
        return failure;
    }
    const wchar_t* wide_mode = mode == FileMode::WRITE ? L"wb" : L"rb";
    std::FILE* handle = nullptr;
#if defined(_MSC_VER)
    if (_wfopen_s(&handle, wide_path, wide_mode) != 0) {
        handle = nullptr;
    }
#else
    handle = _wfopen(wide_path, wide_mode);
#endif
    if (handle == nullptr) {
        return failure;
    }
    return Result<std::FILE*, ErrorCode>{handle, ErrorCode::SUCCESS};
}
#else
inline Result<std::FILE*, ErrorCode> openFile(StringView path, FileMode mode) {
    const Result<std::FILE*, ErrorCode> failure{nullptr, ErrorCode::FILE_OPEN_FAILED};
    if (path.length == 0 || path.length > MAX_PATH_LENGTH || !isValidUtf8(path)) {
        return failure;
    }
    char narrow_path[MAX_PATH_LENGTH + 1];
    for (size_t index = 0; index < path.length; ++index) {
        if (path.pointer[index] == '\0') {
            return failure;
        }
        narrow_path[index] = path.pointer[index];
    }
    narrow_path[path.length] = '\0';
    std::FILE* handle = std::fopen(narrow_path, mode == FileMode::WRITE ? "wb" : "rb");
    if (handle == nullptr) {
        return failure;
    }
    return Result<std::FILE*, ErrorCode>{handle, ErrorCode::SUCCESS};
}

inline bool isSeparator(char character) {
    return character == '/';
}

inline bool copyNarrowPath(StringView path, char (&narrow_path)[MAX_PATH_LENGTH + 1]) {
    if (path.length == 0 || path.length > MAX_PATH_LENGTH) {
        return false;
    }
    for (size_t index = 0; index < path.length; ++index) {
        if (path.pointer[index] == '\0') {
            return false;
        }
        narrow_path[index] = path.pointer[index];
    }
    narrow_path[path.length] = '\0';
    return true;
}

inline bool isDirectory(StringView path) {
    char narrow_path[MAX_PATH_LENGTH + 1];
    struct stat information {};
    return copyNarrowPath(path, narrow_path) && ::stat(narrow_path, &information) == 0 && S_ISDIR(information.st_mode);
}

inline bool makeDirectory(StringView path) {
    char narrow_path[MAX_PATH_LENGTH + 1];
    return copyNarrowPath(path, narrow_path) && ::mkdir(narrow_path, 0777) == 0;
}

inline size_t findCreatableStart(StringView) {
    return 0;
}
#endif

// Creates every missing directory before the last separator of path. An existing directory is kept; a file with
// the same name as a directory, or a directory that cannot be made, fails.
inline ErrorCode createDirectories(StringView path) {
    if (path.length == 0 || path.length > MAX_PATH_LENGTH || !isValidUtf8(path)) {
        return ErrorCode::FILE_OPEN_FAILED;
    }
    size_t last_separator = path.length;
    for (size_t index = 0; index < path.length; ++index) {
        if (isSeparator(path.pointer[index])) {
            last_separator = index;
        }
    }
    if (last_separator == path.length) {
        return ErrorCode::SUCCESS;
    }
    const size_t start = findCreatableStart(path);
    for (size_t index = start; index <= last_separator; ++index) {
        if (!isSeparator(path.pointer[index]) || index == 0 || isSeparator(path.pointer[index - 1]) || index <= start) {
            continue;
        }
        const StringView prefix{path.pointer, index};
        if (isDirectory(prefix)) {
            continue;
        }
        if (!makeDirectory(prefix) && !isDirectory(prefix)) {
            return ErrorCode::FILE_OPEN_FAILED;
        }
    }
    return ErrorCode::SUCCESS;
}

inline ErrorCode writeFile(std::FILE* handle, const void* data, size_t length) {
    if (handle == nullptr) {
        return ErrorCode::FILE_WRITE_FAILED;
    }
    if (length > 0 && std::fwrite(data, 1, length, handle) != length) {
        return ErrorCode::FILE_WRITE_FAILED;
    }
    if (std::fflush(handle) != 0) {
        return ErrorCode::FILE_WRITE_FAILED;
    }
    return ErrorCode::SUCCESS;
}

inline void closeFile(std::FILE* handle) {
    if (handle != nullptr) {
        std::fclose(handle);
    }
}

// call is the KT_RUN_SCENARIO node while a scenario runs; case_rows are the rows of the running case.
struct RunContext {
    uint32_t test_index;
    uint32_t step_index;
    bool has_step_failed;
    bool has_test_failed;
    const Definition* call;
    uint16_t case_rows[MAX_CASE_AXIS_COUNT];
};

// The context a scenario body sees as kt_context. Its own type makes KT_RUN_SCENARIO inside a scenario fail to compile.
struct ScenarioContext : RunContext {};

inline ScenarioContext& accessScenarioContext() {
    static ScenarioContext context{};
    return context;
}

// Hands the caller's state to the scenario context, and the scenario's step and failure back when it returns.
class ScenarioCall {
public:
    ScenarioCall(RunContext& caller, const Definition& call) : _caller(caller) {
        ScenarioContext& context = accessScenarioContext();
        static_cast<RunContext&>(context) = caller;
        context.call = &call;
    }

    ScenarioCall(ScenarioContext&, const Definition&) = delete;
    ScenarioCall(const ScenarioCall&) = delete;
    ScenarioCall& operator=(const ScenarioCall&) = delete;

    // Also runs when an exception leaves the scenario, so the caller finishes the scenario's current step.
    ~ScenarioCall() {
        static_cast<void>(isFailed());
    }

    bool isFailed() const {
        const ScenarioContext& context = accessScenarioContext();
        _caller.step_index = context.step_index;
        _caller.has_step_failed = context.has_step_failed;
        _caller.has_test_failed = context.has_test_failed;
        return context.has_test_failed;
    }

private:
    RunContext& _caller;
};

using ReleaseFunction = void (*)();

struct DefinitionEntry {
    const Definition* definition;
    uint32_t index;
};

// One expanded item of a test: a PRE, STEP or CRITERIA definition, and the KT_RUN_SCENARIO it came through.
struct ItemSource {
    const Definition* definition;
    const Definition* call;
    Number number;
};

// Definitions are collected once and expanded into results: a case group gives one test per case, and a scenario
// gives its items once per KT_RUN_SCENARIO. The *_definitions and *_calls vectors run parallel to the results.
struct Runner {
    std::vector<const Definition*> root_definitions;
    std::vector<const Definition*> pre_condition_sources;
    std::vector<const Definition*> step_sources;
    std::vector<const Definition*> criteria_sources;
    std::vector<const Definition*> scenario_call_sources;
    std::vector<ItemSource> item_scratch;
    std::vector<const Definition*> test_definitions;
    std::vector<const Definition*> pre_condition_definitions;
    std::vector<const Definition*> step_definitions;
    std::vector<const Definition*> criteria_definitions;
    std::vector<const Definition*> pre_condition_calls;
    std::vector<const Definition*> step_calls;
    std::vector<const Definition*> criteria_calls;
    std::vector<const Definition*> scenario_calls;
    std::vector<const Definition*> suite_definitions;
    std::vector<DefinitionEntry> test_lookup;
    std::vector<TestResult> tests;
    std::vector<PreConditionResult> pre_conditions;
    std::vector<StepResult> steps;
    std::vector<CriteriaResult> criterias;
    std::vector<SuiteResult> suites;
    std::vector<CaseGroupResult> case_groups;
    std::vector<ScenarioResult> scenarios;
    std::vector<uint32_t> case_counts;
    std::vector<char> case_id_buffer;
    std::vector<StringView> case_value_names;
    const Definition* too_many_cases_group;
    uint64_t too_many_cases_count;
    uint32_t max_case_count;
    std::vector<uint8_t> is_selected;
    std::vector<uint8_t> has_environment;
    std::vector<uint8_t> is_marked;
    std::vector<uint32_t> waiting_counts;
    std::vector<uint32_t> edge_sources;
    std::vector<uint32_t> edge_targets;
    std::vector<uint32_t> run_order;
    std::vector<ReleaseFunction> releases;
    std::vector<uint8_t> failure_reasons;
    std::FILE* output_file;
    std::vector<uint8_t> record_buffer;
    size_t record_length;
    ErrorCode write_code;
    std::vector<char> suite_name_buffer;
    std::vector<char> message_buffer;
    std::vector<char> value_buffer;
    size_t value_buffer_used;
    bool is_value_buffer_full;
    bool keep_values;
};

inline Runner& accessRunner() {
    static Runner runner{};
    return runner;
}

inline StringView viewText(const char* text) {
    if (text == nullptr) {
        return StringView{nullptr, 0};
    }
    return StringView{text, std::strlen(text)};
}

inline bool isSameText(StringView left, StringView right) {
    if (left.length != right.length) {
        return false;
    }
    return left.length == 0 || std::memcmp(left.pointer, right.pointer, left.length) == 0;
}

inline int compareText(const char* left, const char* right) {
    if (left == nullptr || right == nullptr) {
        return (left == nullptr ? 0 : 1) - (right == nullptr ? 0 : 1);
    }
    return std::strcmp(left, right);
}

inline bool matchWildcard(StringView pattern, StringView text) {
    size_t pattern_offset = 0;
    size_t text_offset = 0;
    size_t star_offset = INVALID_INDEX;
    size_t resume_offset = 0;
    while (text_offset < text.length) {
        const bool has_pattern = pattern_offset < pattern.length;
        if (has_pattern && pattern.pointer[pattern_offset] == '*') {
            star_offset = pattern_offset++;
            resume_offset = text_offset;
        } else if (has_pattern && (pattern.pointer[pattern_offset] == '?' || pattern.pointer[pattern_offset] == text.pointer[text_offset])) {
            ++pattern_offset;
            ++text_offset;
        } else if (star_offset != INVALID_INDEX) {
            pattern_offset = star_offset + 1;
            text_offset = ++resume_offset;
        } else {
            return false;
        }
    }
    while (pattern_offset < pattern.length && pattern.pointer[pattern_offset] == '*') {
        ++pattern_offset;
    }
    return pattern_offset == pattern.length;
}

inline Number makeNumber(const Definition& definition) {
    Number number{};
    for (uint32_t depth = 0; depth < definition.depth && depth < MAX_NUMBER_DEPTH; ++depth) {
        number.values[depth] = definition.numbers[depth];
    }
    number.depth = definition.depth;
    return number;
}

inline int compareNumbers(const Definition& left, const Definition& right) {
    const uint32_t common_depth = left.depth < right.depth ? left.depth : right.depth;
    for (uint32_t depth = 0; depth < common_depth; ++depth) {
        if (left.numbers[depth] != right.numbers[depth]) {
            return left.numbers[depth] < right.numbers[depth] ? -1 : 1;
        }
    }
    return static_cast<int>(left.depth) - static_cast<int>(right.depth);
}

inline int compareNumberValues(const Number& left, const Number& right) {
    const uint32_t common_depth = left.depth < right.depth ? left.depth : right.depth;
    for (uint32_t depth = 0; depth < common_depth && depth < MAX_NUMBER_DEPTH; ++depth) {
        if (left.values[depth] != right.values[depth]) {
            return left.values[depth] < right.values[depth] ? -1 : 1;
        }
    }
    return static_cast<int>(left.depth) - static_cast<int>(right.depth);
}

inline bool isParentNumber(const Number& parent, const Number& child) {
    if (parent.depth + 1 != child.depth) {
        return false;
    }
    for (uint32_t depth = 0; depth < parent.depth && depth < MAX_NUMBER_DEPTH; ++depth) {
        if (parent.values[depth] != child.values[depth]) {
            return false;
        }
    }
    return true;
}

// A scenario item is numbered below its KT_RUN_SCENARIO: item 1.3 of a scenario called as 2 becomes 2.1.3.
inline Number makeItemNumber(const Definition& definition, const Definition* call) {
    if (call == nullptr) {
        return makeNumber(definition);
    }
    Number number{};
    number.values[0] = call->numbers[0];
    for (uint32_t depth = 0; depth < definition.depth && depth + 1 < MAX_NUMBER_DEPTH; ++depth) {
        number.values[depth + 1] = definition.numbers[depth];
    }
    number.depth = static_cast<uint8_t>(definition.depth + 1u < MAX_NUMBER_DEPTH ? definition.depth + 1u : MAX_NUMBER_DEPTH);
    return number;
}

// Tests are ordered by file and line, not by section order, so that indices in reports and event files do not
// change with the link order.
inline bool isDefinedBefore(const Definition* left, const Definition* right) {
    const int file_order = compareText(left->file, right->file);
    if (file_order != 0) {
        return file_order < 0;
    }
    if (left->line != right->line) {
        return left->line < right->line;
    }
    return compareText(left->id, right->id) < 0;
}

inline bool isEntryBefore(const DefinitionEntry& left, const DefinitionEntry& right) {
    return std::less<const Definition*>{}(left.definition, right.definition);
}

inline uint32_t findTestIndex(const Runner& runner, const Definition* definition) {
    const DefinitionEntry key{definition, 0};
    const auto found = std::lower_bound(runner.test_lookup.begin(), runner.test_lookup.end(), key, isEntryBefore);
    if (found == runner.test_lookup.end() || found->definition != definition) {
        return INVALID_INDEX;
    }
    return found->index;
}

inline void removeDuplicates(std::vector<const Definition*>& definitions) {
    std::sort(definitions.begin(), definitions.end(), std::less<const Definition*>{});
    definitions.erase(std::unique(definitions.begin(), definitions.end()), definitions.end());
}

inline bool isOwnerBefore(const Definition* left, const Definition* right) {
    if (left->owner != right->owner) {
        return std::less<const Definition*>{}(left->owner, right->owner);
    }
    const int number_order = compareNumbers(*left, *right);
    if (number_order != 0) {
        return number_order < 0;
    }
    return left->line < right->line;
}

// Items sorted by owner, then number and line. Returns the items of one owner.
inline Span<const Definition*> findOwnedItems(const std::vector<const Definition*>& sources, const Definition* owner) {
    const auto is_owner_before = [](const Definition* item, const Definition* key) { return std::less<const Definition*>{}(item->owner, key); };
    const auto is_key_before = [](const Definition* key, const Definition* item) { return std::less<const Definition*>{}(key, item->owner); };
    const auto first = std::lower_bound(sources.begin(), sources.end(), owner, is_owner_before);
    const auto last = std::upper_bound(first, sources.end(), owner, is_key_before);
    return Span<const Definition*>{sources.data() + (first - sources.begin()), static_cast<size_t>(last - first)};
}

inline void collectDefinitions(Runner& runner) {
    runner.root_definitions.clear();
    runner.pre_condition_sources.clear();
    runner.step_sources.clear();
    runner.criteria_sources.clear();
    runner.scenario_call_sources.clear();
    runner.suite_definitions.clear();
    const Span<DefinitionSlot> slots = findDefinitionSlots();
    for (size_t index = 0; index < slots.length; ++index) {
        const Definition* definition = readDefinitionSlot(slots, index);
        if (definition == nullptr) {
            continue;
        }
        switch (definition->kind) {
        case DefinitionKind::TEST:
        case DefinitionKind::POST_CONDITION:
        case DefinitionKind::CASE_GROUP:
            runner.root_definitions.push_back(definition);
            break;
        case DefinitionKind::PRE_CONDITION:
            runner.pre_condition_sources.push_back(definition);
            break;
        case DefinitionKind::STEP:
            runner.step_sources.push_back(definition);
            break;
        case DefinitionKind::CRITERIA:
            runner.criteria_sources.push_back(definition);
            break;
        case DefinitionKind::SCENARIO_CALL:
            runner.scenario_call_sources.push_back(definition);
            break;
        case DefinitionKind::SUITE:
            runner.suite_definitions.push_back(definition);
            break;
        case DefinitionKind::SCENARIO:
            break;
        }
    }
    removeDuplicates(runner.root_definitions);
    removeDuplicates(runner.pre_condition_sources);
    removeDuplicates(runner.step_sources);
    removeDuplicates(runner.criteria_sources);
    removeDuplicates(runner.scenario_call_sources);
    removeDuplicates(runner.suite_definitions);
    std::sort(runner.root_definitions.begin(), runner.root_definitions.end(), isDefinedBefore);
    std::sort(runner.pre_condition_sources.begin(), runner.pre_condition_sources.end(), isOwnerBefore);
    std::sort(runner.step_sources.begin(), runner.step_sources.end(), isOwnerBefore);
    std::sort(runner.criteria_sources.begin(), runner.criteria_sources.end(), isOwnerBefore);
    std::sort(runner.scenario_call_sources.begin(), runner.scenario_call_sources.end(), isOwnerBefore);
}

inline void sortSuites(Runner& runner) {
    std::sort(runner.suite_definitions.begin(), runner.suite_definitions.end(), [](const Definition* left, const Definition* right) {
        const int name_order = compareText(left->id, right->id);
        if (name_order != 0) {
            return name_order < 0;
        }
        return isDefinedBefore(left, right);
    });
}

constexpr uint64_t MAX_CASE_COMBINATIONS{uint64_t{1} << 24};

// Visits the row numbers of every combination of a case group, axis 1 outermost, and tells whether each is valid.
template <typename Visit>
void forEachCaseCombination(const CaseAxes& cases, Visit&& visit) {
    uint16_t rows[MAX_CASE_AXIS_COUNT]{INVALID_ROW, INVALID_ROW, INVALID_ROW, INVALID_ROW};
    const uint32_t axis_count = cases.axis_count < MAX_CASE_AXIS_COUNT ? cases.axis_count : MAX_CASE_AXIS_COUNT;
    for (uint32_t axis = 0; axis < axis_count; ++axis) {
        if (cases.axes[axis].row_count == 0) {
            return;
        }
        rows[axis] = 0;
    }
    if (axis_count == 0) {
        return;
    }
    while (true) {
        visit(rows, cases.valid == nullptr || cases.valid(rows));
        uint32_t axis = axis_count;
        while (axis > 0) {
            --axis;
            if (static_cast<uint32_t>(rows[axis]) + 1u < cases.axes[axis].row_count) {
                ++rows[axis];
                break;
            }
            rows[axis] = 0;
            if (axis == 0) {
                return;
            }
        }
    }
}

inline uint64_t countCaseCombinations(const CaseAxes& cases) {
    uint64_t product = 1;
    for (uint32_t axis = 0; axis < cases.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
        product *= cases.axes[axis].row_count;
        if (product > MAX_CASE_COMBINATIONS) {
            return product;
        }
    }
    return cases.axis_count == 0 ? 0 : product;
}

inline size_t measureCaseId(const Definition& group, const uint16_t* rows) {
    size_t length = std::strlen(group.id) + 2;
    for (uint32_t axis = 0; axis < group.cases->axis_count; ++axis) {
        length += std::strlen(group.cases->axes[axis].row_name(rows[axis])) + (axis == 0 ? 0 : 1);
    }
    return length;
}

// Counts the cases of every group before anything is allocated, so that the tables are made once (RULE-004).
inline ErrorCode countCases(Runner& runner, const RunOptions& options, size_t& id_length, size_t& value_name_count) {
    runner.max_case_count = options.max_case_count == 0 ? DEFAULT_MAX_CASE_COUNT : options.max_case_count;
    runner.too_many_cases_group = nullptr;
    runner.too_many_cases_count = 0;
    runner.case_counts.clear();
    id_length = 0;
    value_name_count = 0;
    uint64_t total = 0;
    for (const Definition* definition : runner.root_definitions) {
        if (definition->kind != DefinitionKind::CASE_GROUP || definition->cases == nullptr) {
            continue;
        }
        const CaseAxes& cases = *definition->cases;
        const uint64_t combinations = countCaseCombinations(cases);
        // A group with more combinations than MAX_CASE_COMBINATIONS is not walked; it counts as all combinations.
        uint32_t count = 0;
        if (combinations <= MAX_CASE_COMBINATIONS) {
            forEachCaseCombination(cases, [&count](const uint16_t*, bool is_valid) { count += is_valid ? 1u : 0u; });
        }
        total += combinations > MAX_CASE_COMBINATIONS ? combinations : count;
        if (total > runner.max_case_count) {
            runner.too_many_cases_group = definition;
            runner.too_many_cases_count = total;
            return ErrorCode::TOO_MANY_CASES;
        }
        runner.case_counts.push_back(count);
        forEachCaseCombination(cases, [&id_length, definition](const uint16_t* rows, bool is_valid) {
            id_length += is_valid ? measureCaseId(*definition, rows) : 0;
        });
        for (uint32_t axis = 0; axis < cases.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
            value_name_count += cases.axes[axis].row_count;
        }
    }
    return ErrorCode::SUCCESS;
}

inline void createTables(Runner& runner, const RunOptions& options, size_t test_count, size_t id_length, size_t value_name_count) {
    runner.tests.clear();
    runner.tests.reserve(test_count);
    runner.test_definitions.clear();
    runner.test_definitions.reserve(test_count);
    runner.case_groups.clear();
    runner.case_groups.reserve(runner.case_counts.size());
    runner.case_id_buffer.clear();
    runner.case_id_buffer.reserve(id_length);
    runner.case_value_names.clear();
    runner.case_value_names.reserve(value_name_count);
    runner.suites.clear();
    runner.suites.reserve(runner.suite_definitions.size());
    runner.is_selected.assign(test_count, 0);
    runner.has_environment.assign(test_count, 0);
    runner.is_marked.assign(test_count, 0);
    runner.waiting_counts.assign(test_count, 0);
    runner.edge_sources.clear();
    runner.edge_targets.clear();
    runner.run_order.clear();
    runner.run_order.reserve(test_count);
    runner.releases.clear();
    runner.releases.reserve(test_count);
    runner.failure_reasons.assign(test_count, 0);
    runner.record_length = 0;
    runner.write_code = ErrorCode::SUCCESS;
    runner.value_buffer.assign(options.value_buffer_bytes == 0 ? DEFAULT_VALUE_BUFFER_BYTES : options.value_buffer_bytes, char{0});
    runner.value_buffer_used = 0;
    runner.is_value_buffer_full = false;
    runner.keep_values = options.keep_values;
}

inline SourceLocation locate(const Definition& definition) {
    return SourceLocation{viewText(definition.file), definition.line};
}

inline TestResult makeTestResult(const Definition& definition) {
    TestResult test{};
    test.location = locate(definition);
    test.id = viewText(definition.id);
    test.summary = viewText(definition.text);
    test.kind = definition.kind == DefinitionKind::POST_CONDITION ? TestKind::POST_CONDITION : TestKind::TEST;
    test.status = TestStatus::NOT_RUN;
    test.target_test_index = INVALID_INDEX;
    test.case_group_index = INVALID_INDEX;
    for (uint16_t& row : test.axis_value_indices) {
        row = INVALID_ROW;
    }
    return test;
}

inline StringView appendCaseId(Runner& runner, const Definition& group, const uint16_t* rows) {
    const size_t start = runner.case_id_buffer.size();
    const auto append = [&runner](const char* text) {
        runner.case_id_buffer.insert(runner.case_id_buffer.end(), text, text + std::strlen(text));
    };
    append(group.id);
    append("[");
    for (uint32_t axis = 0; axis < group.cases->axis_count; ++axis) {
        if (axis > 0) {
            append(",");
        }
        append(group.cases->axes[axis].row_name(rows[axis]));
    }
    append("]");
    return StringView{runner.case_id_buffer.data() + start, runner.case_id_buffer.size() - start};
}

inline void expandCaseGroup(Runner& runner, const Definition& group, uint32_t count) {
    const CaseAxes& cases = *group.cases;
    const auto group_index = static_cast<uint32_t>(runner.case_groups.size());
    CaseGroupResult result{};
    result.location = locate(group);
    result.id = viewText(group.id);
    result.summary = viewText(group.text);
    result.axis_count = cases.axis_count;
    for (uint32_t axis = 0; axis < cases.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
        result.axis_names[axis] = viewText(cases.axes[axis].name);
        const size_t first = runner.case_value_names.size();
        for (uint32_t row = 0; row < cases.axes[axis].row_count; ++row) {
            runner.case_value_names.push_back(viewText(cases.axes[axis].row_name(row)));
        }
        result.axis_values[axis] = Span<StringView>{runner.case_value_names.data() + first, cases.axes[axis].row_count};
    }
    result.first_test_index = static_cast<uint32_t>(runner.tests.size());
    result.case_count = count;
    result.excluded_count = static_cast<uint32_t>(countCaseCombinations(cases) - count);
    runner.case_groups.push_back(result);
    forEachCaseCombination(cases, [&runner, &group, group_index](const uint16_t* rows, bool is_valid) {
        if (!is_valid) {
            return;
        }
        TestResult test = makeTestResult(group);
        test.id = appendCaseId(runner, group, rows);
        test.case_group_index = group_index;
        for (uint32_t axis = 0; axis < group.cases->axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
            test.axis_value_indices[axis] = rows[axis];
        }
        runner.tests.push_back(test);
        runner.test_definitions.push_back(&group);
    });
}

inline void expandTests(Runner& runner) {
    size_t group_position = 0;
    runner.test_lookup.clear();
    runner.test_lookup.reserve(runner.root_definitions.size());
    for (const Definition* definition : runner.root_definitions) {
        runner.test_lookup.push_back(DefinitionEntry{definition, static_cast<uint32_t>(runner.tests.size())});
        if (definition->kind == DefinitionKind::CASE_GROUP) {
            if (definition->cases != nullptr) {
                expandCaseGroup(runner, *definition, runner.case_counts[group_position++]);
            }
            continue;
        }
        runner.tests.push_back(makeTestResult(*definition));
        runner.test_definitions.push_back(definition);
    }
    std::sort(runner.test_lookup.begin(), runner.test_lookup.end(), isEntryBefore);
    for (size_t index = 0; index < runner.tests.size(); ++index) {
        const Definition* target = runner.test_definitions[index]->target;
        runner.tests[index].target_test_index = target == nullptr ? INVALID_INDEX : findTestIndex(runner, target);
    }
}

// Items of one test: its own, then those of each called scenario under the call number; sorted by number, and items
// outside a scenario come before scenario items of the same number.
inline void gatherItems(Runner& runner, const std::vector<const Definition*>& sources, const Definition* owner,
                        Span<const Definition*> calls) {
    runner.item_scratch.clear();
    const Span<const Definition*> own = findOwnedItems(sources, owner);
    for (size_t index = 0; index < own.length; ++index) {
        runner.item_scratch.push_back(ItemSource{own.pointer[index], nullptr, makeNumber(*own.pointer[index])});
    }
    for (size_t call = 0; call < calls.length; ++call) {
        const Span<const Definition*> called = findOwnedItems(sources, calls.pointer[call]->target);
        for (size_t index = 0; index < called.length; ++index) {
            runner.item_scratch.push_back(ItemSource{called.pointer[index], calls.pointer[call], makeItemNumber(*called.pointer[index], calls.pointer[call])});
        }
    }
    std::stable_sort(runner.item_scratch.begin(), runner.item_scratch.end(), [](const ItemSource& left, const ItemSource& right) {
        const int number_order = compareNumberValues(left.number, right.number);
        if (number_order != 0) {
            return number_order < 0;
        }
        return left.call == nullptr && right.call != nullptr;
    });
}

inline size_t countItems(const std::vector<const Definition*>& sources, const Definition* owner, Span<const Definition*> calls) {
    size_t count = findOwnedItems(sources, owner).length;
    for (size_t call = 0; call < calls.length; ++call) {
        count += findOwnedItems(sources, calls.pointer[call]->target).length;
    }
    return count;
}

inline uint32_t findScenarioIndex(Span<const Definition*> calls, uint32_t first_scenario, const Definition* call) {
    for (size_t index = 0; call != nullptr && index < calls.length; ++index) {
        if (calls.pointer[index] == call) {
            return first_scenario + static_cast<uint32_t>(index);
        }
    }
    return INVALID_INDEX;
}

template <typename Item>
void linkItems(Runner& runner, uint32_t test_index, Span<const Definition*> calls, uint32_t first_scenario, std::vector<const Definition*>& definitions,
               std::vector<const Definition*>& item_calls, std::vector<Item>& items, uint32_t TestResult::*first_index, uint32_t TestResult::*count) {
    TestResult& test = runner.tests[test_index];
    static_cast<void>(test);
    test.*first_index = runner.item_scratch.empty() ? INVALID_INDEX : static_cast<uint32_t>(items.size());
    test.*count = static_cast<uint32_t>(runner.item_scratch.size());
    const auto first = static_cast<uint32_t>(items.size());
    for (const ItemSource& source : runner.item_scratch) {
        Item item{};
        item.number = source.number;
        item.test_index = test_index;
        item.parent_index = INVALID_INDEX;
        item.scenario_index = findScenarioIndex(calls, first_scenario, source.call);
        for (uint32_t candidate = first; candidate < items.size(); ++candidate) {
            if (isParentNumber(items[candidate].number, item.number)) {
                item.parent_index = candidate;
                break;
            }
        }
        items.push_back(item);
        definitions.push_back(source.definition);
        item_calls.push_back(source.call);
    }
}

inline uint32_t findStepAtLine(const Runner& runner, uint32_t test_index, const Definition* call, uint32_t line) {
    const TestResult& test = runner.tests[test_index];
    uint32_t found = INVALID_INDEX;
    uint32_t found_line = 0;
    for (uint32_t step = test.first_step_index; step < test.first_step_index + test.step_count; ++step) {
        if (runner.step_calls[step] != call) {
            continue;
        }
        const uint32_t step_line = runner.step_definitions[step]->line;
        if (step_line <= line && (found == INVALID_INDEX || step_line >= found_line)) {
            found = step;
            found_line = step_line;
        }
    }
    return found;
}

inline void clearItemTables(Runner& runner, size_t pre_condition_count, size_t step_count, size_t criteria_count, size_t scenario_count) {
    const auto reset = [](auto& vector, size_t count) {
        vector.clear();
        vector.reserve(count);
    };
    reset(runner.pre_conditions, pre_condition_count);
    reset(runner.pre_condition_definitions, pre_condition_count);
    reset(runner.pre_condition_calls, pre_condition_count);
    reset(runner.steps, step_count);
    reset(runner.step_definitions, step_count);
    reset(runner.step_calls, step_count);
    reset(runner.criterias, criteria_count);
    reset(runner.criteria_definitions, criteria_count);
    reset(runner.criteria_calls, criteria_count);
    reset(runner.scenarios, scenario_count);
    reset(runner.scenario_calls, scenario_count);
}

inline void linkDefinitions(Runner& runner) {
    size_t pre_condition_count = 0;
    size_t step_count = 0;
    size_t criteria_count = 0;
    size_t scenario_count = 0;
    for (const Definition* definition : runner.test_definitions) {
        const Span<const Definition*> calls = findOwnedItems(runner.scenario_call_sources, definition);
        pre_condition_count += countItems(runner.pre_condition_sources, definition, calls);
        step_count += countItems(runner.step_sources, definition, calls);
        criteria_count += countItems(runner.criteria_sources, definition, calls);
        scenario_count += calls.length;
    }
    clearItemTables(runner, pre_condition_count, step_count, criteria_count, scenario_count);
    for (uint32_t test_index = 0; test_index < runner.tests.size(); ++test_index) {
        const Definition* definition = runner.test_definitions[test_index];
        const Span<const Definition*> calls = findOwnedItems(runner.scenario_call_sources, definition);
        const auto first_scenario = static_cast<uint32_t>(runner.scenarios.size());
        for (size_t call = 0; call < calls.length; ++call) {
            const Definition& node = *calls.pointer[call];
            ScenarioResult scenario{};
            scenario.location = locate(*node.target);
            scenario.call_location = locate(node);
            scenario.name = viewText(node.target->id);
            scenario.number = makeNumber(node);
            scenario.test_index = test_index;
            runner.scenarios.push_back(scenario);
            runner.scenario_calls.push_back(&node);
        }
        gatherItems(runner, runner.pre_condition_sources, definition, calls);
        linkItems(runner, test_index, calls, first_scenario, runner.pre_condition_definitions, runner.pre_condition_calls, runner.pre_conditions,
                  &TestResult::first_pre_condition_index, &TestResult::pre_condition_count);
        gatherItems(runner, runner.step_sources, definition, calls);
        linkItems(runner, test_index, calls, first_scenario, runner.step_definitions, runner.step_calls, runner.steps, &TestResult::first_step_index,
                  &TestResult::step_count);
        gatherItems(runner, runner.criteria_sources, definition, calls);
        linkItems(runner, test_index, calls, first_scenario, runner.criteria_definitions, runner.criteria_calls, runner.criterias,
                  &TestResult::first_criteria_index, &TestResult::criteria_count);
    }
    for (size_t index = 0; index < runner.pre_conditions.size(); ++index) {
        PreConditionResult& pre_condition = runner.pre_conditions[index];
        pre_condition.target_test_index = findTestIndex(runner, runner.pre_condition_definitions[index]->target);
        pre_condition.status = CriteriaStatus::PENDING;
    }
    for (size_t index = 0; index < runner.steps.size(); ++index) {
        const Definition& definition = *runner.step_definitions[index];
        StepResult& step = runner.steps[index];
        step.location = locate(definition);
        step.description = viewText(definition.text);
        step.status = StepStatus::TO_DO;
    }
    for (size_t index = 0; index < runner.criterias.size(); ++index) {
        const Definition& definition = *runner.criteria_definitions[index];
        CriteriaResult& criteria = runner.criterias[index];
        criteria.location = locate(definition);
        criteria.description = viewText(definition.text);
        criteria.type = definition.criteria_type;
        criteria.status = CriteriaStatus::PENDING;
        criteria.step_index = findStepAtLine(runner, criteria.test_index, runner.criteria_calls[index], definition.line);
    }
}

inline ErrorCode assignSuites(Runner& runner) {
    for (size_t index = 0; index < runner.suite_definitions.size(); ++index) {
        const Definition& definition = *runner.suite_definitions[index];
        const StringView name = viewText(definition.id);
        if (runner.suites.empty() || !isSameText(runner.suites.back().name, name)) {
            if (runner.suites.size() >= MAX_SUITE_COUNT) {
                return ErrorCode::TOO_MANY_SUITES;
            }
            runner.suites.push_back(SuiteResult{name, static_cast<uint32_t>(runner.suites.size())});
        }
        const uint64_t suite_bit = uint64_t{1} << runner.suites.back().suite_index;
        for (TestResult& test : runner.tests) {
            if (test.kind != TestKind::TEST) {
                continue;
            }
            for (uint32_t pattern = 0; pattern < definition.pattern_count; ++pattern) {
                if (matchWildcard(viewText(definition.patterns[pattern]), test.id)) {
                    test.suite_mask |= suite_bit;
                    break;
                }
            }
        }
    }
    return ErrorCode::SUCCESS;
}

inline bool isChosen(const TestResult& test, bool has_suite, uint64_t suite_bit, const RunOptions& options) {
    const bool has_filter = options.test_filter.pointer != nullptr;
    if (!has_suite && !has_filter) {
        return true;
    }
    if (test.kind != TestKind::TEST) {
        return false;
    }
    const bool is_in_suite = !has_suite || (test.suite_mask & suite_bit) != 0;
    const bool is_filtered = !has_filter || matchWildcard(options.test_filter, test.id) || matchWildcard(options.test_filter, test.summary);
    return is_in_suite && is_filtered;
}

inline bool spreadSelection(Runner& runner) {
    bool has_changed = false;
    for (const PreConditionResult& pre_condition : runner.pre_conditions) {
        const uint32_t target = pre_condition.target_test_index;
        if (target != INVALID_INDEX && runner.is_selected[pre_condition.test_index] != 0 && runner.is_selected[target] == 0) {
            runner.is_selected[target] = 1;
            has_changed = true;
        }
    }
    for (size_t index = 0; index < runner.tests.size(); ++index) {
        const uint32_t target = runner.tests[index].target_test_index;
        if (target != INVALID_INDEX && runner.is_selected[index] == 0 && runner.is_selected[target] != 0) {
            runner.is_selected[index] = 1;
            has_changed = true;
        }
    }
    return has_changed;
}

inline ErrorCode selectTests(Runner& runner, const RunOptions& options) {
    const bool has_suite = options.suite_name.pointer != nullptr;
    uint64_t suite_bit = 0;
    if (has_suite) {
        for (const SuiteResult& suite : runner.suites) {
            if (isSameText(suite.name, options.suite_name)) {
                suite_bit = uint64_t{1} << suite.suite_index;
            }
        }
        if (suite_bit == 0) {
            return ErrorCode::UNKNOWN_SUITE;
        }
    }
    for (size_t index = 0; index < runner.tests.size(); ++index) {
        runner.is_selected[index] = isChosen(runner.tests[index], has_suite, suite_bit, options) ? 1 : 0;
    }
    while (spreadSelection(runner)) {
    }
    return ErrorCode::SUCCESS;
}

inline void addEdge(Runner& runner, uint32_t before, uint32_t after) {
    runner.edge_sources.push_back(before);
    runner.edge_targets.push_back(after);
}

inline void markUsers(Runner& runner, uint32_t target) {
    std::fill(runner.is_marked.begin(), runner.is_marked.end(), uint8_t{0});
    runner.is_marked[target] = 1;
    bool has_changed = true;
    while (has_changed) {
        has_changed = false;
        for (const PreConditionResult& pre_condition : runner.pre_conditions) {
            const uint32_t used = pre_condition.target_test_index;
            if (used != INVALID_INDEX && runner.is_marked[used] != 0 && runner.is_marked[pre_condition.test_index] == 0) {
                runner.is_marked[pre_condition.test_index] = 1;
                has_changed = true;
            }
        }
    }
}

inline void buildEdges(Runner& runner) {
    const auto test_count = static_cast<uint32_t>(runner.tests.size());
    for (const PreConditionResult& pre_condition : runner.pre_conditions) {
        if (pre_condition.target_test_index != INVALID_INDEX && runner.is_selected[pre_condition.test_index] != 0) {
            addEdge(runner, pre_condition.target_test_index, pre_condition.test_index);
        }
    }
    for (uint32_t post = 0; post < test_count; ++post) {
        const uint32_t target = runner.tests[post].target_test_index;
        if (target == INVALID_INDEX || runner.is_selected[post] == 0) {
            continue;
        }
        markUsers(runner, target);
        for (uint32_t user = 0; user < test_count; ++user) {
            if (user != post && runner.is_marked[user] != 0 && runner.is_selected[user] != 0) {
                addEdge(runner, user, post);
            }
        }
    }
    for (const uint32_t after : runner.edge_targets) {
        ++runner.waiting_counts[after];
    }
}

inline uint32_t findReadyTest(const Runner& runner) {
    for (uint32_t index = 0; index < runner.tests.size(); ++index) {
        if (runner.is_selected[index] != 0 && runner.is_marked[index] == 0 && runner.waiting_counts[index] == 0) {
            return index;
        }
    }
    return INVALID_INDEX;
}

inline ErrorCode orderTests(Runner& runner) {
    buildEdges(runner);
    size_t selected_count = 0;
    for (const uint8_t is_selected : runner.is_selected) {
        selected_count += is_selected;
    }
    std::fill(runner.is_marked.begin(), runner.is_marked.end(), uint8_t{0});
    while (runner.run_order.size() < selected_count) {
        const uint32_t ready = findReadyTest(runner);
        if (ready == INVALID_INDEX) {
            runner.run_order.clear();
            return ErrorCode::CYCLIC_PRECONDITION;
        }
        runner.is_marked[ready] = 1;
        runner.run_order.push_back(ready);
        for (size_t edge = 0; edge < runner.edge_sources.size(); ++edge) {
            if (runner.edge_sources[edge] == ready) {
                --runner.waiting_counts[runner.edge_targets[edge]];
            }
        }
    }
    return ErrorCode::SUCCESS;
}

inline ErrorCode prepareTests(Runner& runner, const RunOptions& options) {
    collectDefinitions(runner);
    sortSuites(runner);
    size_t id_length = 0;
    size_t value_name_count = 0;
    const ErrorCode case_code = countCases(runner, options, id_length, value_name_count);
    if (case_code != ErrorCode::SUCCESS) {
        runner.root_definitions.clear();
        runner.case_counts.clear();
        createTables(runner, options, 0, 0, 0);
        expandTests(runner);
        linkDefinitions(runner);
        return case_code;
    }
    size_t test_count = 0;
    for (const Definition* definition : runner.root_definitions) {
        test_count += definition->kind == DefinitionKind::CASE_GROUP ? 0 : 1;
    }
    for (const uint32_t count : runner.case_counts) {
        test_count += count;
    }
    createTables(runner, options, test_count, id_length, value_name_count);
    expandTests(runner);
    linkDefinitions(runner);
    const ErrorCode suite_code = assignSuites(runner);
    if (suite_code != ErrorCode::SUCCESS) {
        return suite_code;
    }
    return selectTests(runner, options);
}

// Longest text of a value that is not a string: "<sizeof=18446744073709551615>" (29), "-1.7976931348623157e+308"
// (24), "-9223372036854775808" (20), "0xffffffffffffffff" (18), plus the terminating NUL.
constexpr size_t MAX_NUMBER_TEXT_LENGTH{32};
static_assert(sizeof("<sizeof=18446744073709551615>") <= MAX_NUMBER_TEXT_LENGTH, "number text does not fit");
static_assert(sizeof("-1.7976931348623157e+308") <= MAX_NUMBER_TEXT_LENGTH, "number text does not fit");
static_assert(sizeof("-9223372036854775808") <= MAX_NUMBER_TEXT_LENGTH, "number text does not fit");
static_assert(sizeof("0xffffffffffffffff") <= MAX_NUMBER_TEXT_LENGTH, "number text does not fit");

inline uint64_t maskToSize(uint64_t bits, uint32_t byte_size) {
    if (byte_size == 0 || byte_size >= sizeof(uint64_t)) {
        return bits;
    }
    return bits & ((uint64_t{1} << (byte_size * 8u)) - 1u);
}

inline size_t clampFormatted(int length) {
    if (length < 0) {
        return 0;
    }
    const auto size = static_cast<size_t>(length);
    return size < MAX_NUMBER_TEXT_LENGTH ? size : MAX_NUMBER_TEXT_LENGTH - 1;
}

// Writes the integer part of a value (integer, enum, pointer) with constant formats only (RULE-017).
inline size_t formatInteger(const CriteriaValue& value, char (&buffer)[MAX_NUMBER_TEXT_LENGTH]) {
    const bool is_signed = value.kind == ValueKind::IS_SIGNED || value.kind == ValueKind::IS_ENUM_SIGNED;
    if (value.base == NumberBase::IS_HEXADECIMAL || value.kind == ValueKind::IS_POINTER) {
        const auto bits = static_cast<unsigned long long>(maskToSize(value.bits, value.byte_size));
        return clampFormatted(std::snprintf(buffer, sizeof(buffer), "0x%llx", bits));
    }
    if (is_signed) {
        int64_t signed_value = 0;
        std::memcpy(&signed_value, &value.bits, sizeof(signed_value));
        return clampFormatted(std::snprintf(buffer, sizeof(buffer), "%lld", static_cast<long long>(signed_value)));
    }
    return clampFormatted(std::snprintf(buffer, sizeof(buffer), "%llu", static_cast<unsigned long long>(value.bits)));
}

// Hands the text of a value to sink(const char*, size_t) in pieces. A string comes straight from value.text, so a
// value that still points at the user's string is written without a copy.
template <typename Sink>
void forEachValuePiece(const CriteriaValue& value, Sink&& sink) {
    char buffer[MAX_NUMBER_TEXT_LENGTH];
    switch (value.kind) {
    case ValueKind::IS_EMPTY:
        return;
    case ValueKind::IS_BOOLEAN:
        if (value.bits != 0) {
            sink("true", 4);
        } else {
            sink("false", 5);
        }
        return;
    case ValueKind::IS_NULL_POINTER:
        sink("nullptr", 7);
        return;
    case ValueKind::IS_FLOATING: {
        double number = 0.0;
        std::memcpy(&number, &value.bits, sizeof(number));
        sink(buffer, clampFormatted(std::snprintf(buffer, sizeof(buffer), "%.17g", number)));
        return;
    }
    case ValueKind::IS_SIGNED:
    case ValueKind::IS_UNSIGNED:
    case ValueKind::IS_POINTER:
        sink(buffer, formatInteger(value, buffer));
        return;
    case ValueKind::IS_ENUM_SIGNED:
    case ValueKind::IS_ENUM_UNSIGNED:
        if (value.enum_name != nullptr) {
            sink(value.enum_name, std::strlen(value.enum_name));
            sink("(", 1);
            sink(buffer, formatInteger(value, buffer));
            sink(")", 1);
        } else {
            sink(buffer, formatInteger(value, buffer));
        }
        return;
    case ValueKind::IS_TEXT:
        sink("\"", 1);
        sink(value.text.pointer, value.text.length);
        if (value.is_truncated) {
            sink("...", 3);
        }
        sink("\"", 1);
        return;
    case ValueKind::IS_OPAQUE:
        sink(buffer, clampFormatted(std::snprintf(buffer, sizeof(buffer), "<sizeof=%llu>", static_cast<unsigned long long>(value.byte_size))));
        return;
    }
}

inline size_t measureValue(const CriteriaValue& value) {
    size_t length = 0;
    forEachValuePiece(value, [&length](const char*, size_t piece_length) { length += piece_length; });
    return length;
}

inline size_t measureText(const char* text) {
    return sizeof(uint32_t) + (text == nullptr ? 0 : std::strlen(text));
}

inline size_t alignRecord(size_t length) {
    return (length + file::RECORD_ALIGNMENT - 1) / file::RECORD_ALIGNMENT * file::RECORD_ALIGNMENT;
}

inline size_t measureRecordCapacity(const Runner& runner) {
    size_t capacity = sizeof(file::RecordHeader) + sizeof(file::ChangeCriteriaStatusBody);
    const auto keepLarger = [&capacity](size_t length) {
        capacity = length > capacity ? length : capacity;
    };
    const auto measureView = [](StringView text) { return sizeof(uint32_t) + text.length; };
    for (const TestResult& test : runner.tests) {
        keepLarger(sizeof(file::RecordHeader) + sizeof(file::DefineTestBody) + measureView(test.id) + measureView(test.summary) +
                   measureView(test.location.file));
    }
    for (const CaseGroupResult& group : runner.case_groups) {
        size_t length = sizeof(file::RecordHeader) + sizeof(file::DefineCaseGroupBody) + measureView(group.id) + measureView(group.summary) +
                        measureView(group.location.file);
        for (uint32_t axis = 0; axis < group.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
            length += measureView(group.axis_names[axis]);
            for (size_t row = 0; row < group.axis_values[axis].length; ++row) {
                length += measureView(group.axis_values[axis].pointer[row]);
            }
        }
        keepLarger(length);
    }
    for (const ScenarioResult& scenario : runner.scenarios) {
        keepLarger(sizeof(file::RecordHeader) + sizeof(file::DefineScenarioBody) + measureView(scenario.name) + measureView(scenario.location.file) +
                   measureView(scenario.call_location.file));
    }
    for (const Definition* definition : runner.step_definitions) {
        keepLarger(sizeof(file::RecordHeader) + sizeof(file::DefineStepBody) + measureText(definition->text));
    }
    for (const Definition* definition : runner.criteria_definitions) {
        keepLarger(sizeof(file::RecordHeader) + sizeof(file::DefineCriteriaBody) + measureText(definition->text));
    }
    for (const Definition* definition : runner.suite_definitions) {
        keepLarger(sizeof(file::RecordHeader) + sizeof(file::DefineSuiteBody) + measureText(definition->id));
    }
    return alignRecord(capacity);
}

inline void writeBytes(Runner& runner, const void* data, size_t length) {
    if (runner.write_code != ErrorCode::SUCCESS) {
        return;
    }
    runner.write_code = writeFile(runner.output_file, data, length);
}

inline bool beginRecord(Runner& runner, file::RecordKind kind, const void* body, size_t body_length) {
    if (runner.output_file == nullptr || sizeof(file::RecordHeader) + body_length > runner.record_buffer.size()) {
        return false;
    }
    const file::RecordHeader header{0, kind, 0};
    std::memcpy(runner.record_buffer.data(), &header, sizeof(header));
    std::memcpy(runner.record_buffer.data() + sizeof(header), body, body_length);
    runner.record_length = sizeof(header) + body_length;
    return true;
}

inline void appendText(Runner& runner, StringView text) {
    const size_t length = sizeof(uint32_t) + text.length;
    if (runner.record_length + length > runner.record_buffer.size()) {
        runner.record_length = runner.record_buffer.size() + 1;
        return;
    }
    const auto text_length = static_cast<uint32_t>(text.length);
    std::memcpy(runner.record_buffer.data() + runner.record_length, &text_length, sizeof(text_length));
    if (text.length > 0) {
        std::memcpy(runner.record_buffer.data() + runner.record_length + sizeof(text_length), text.pointer, text.length);
    }
    runner.record_length += length;
}

// One record is written with one fwrite and one fflush, so a reader that follows the growing file only ever sees
// a partial record at the end, which the length header tells it to wait for.
inline void finishRecord(Runner& runner) {
    if (runner.record_length > runner.record_buffer.size()) {
        runner.write_code = ErrorCode::FILE_WRITE_FAILED;
        return;
    }
    const size_t aligned = alignRecord(runner.record_length);
    if (aligned > runner.record_buffer.size()) {
        runner.write_code = ErrorCode::FILE_WRITE_FAILED;
        return;
    }
    std::memset(runner.record_buffer.data() + runner.record_length, 0, aligned - runner.record_length);
    const auto record_length = static_cast<uint32_t>(aligned);
    std::memcpy(runner.record_buffer.data(), &record_length, sizeof(record_length));
    writeBytes(runner, runner.record_buffer.data(), aligned);
}

template <typename Body>
void writeFixedRecord(Runner& runner, file::RecordKind kind, const Body& body) {
    if (beginRecord(runner, kind, &body, sizeof(body))) {
        finishRecord(runner);
    }
}

inline uint64_t readCurrentMilliseconds() {
    const auto elapsed = std::chrono::system_clock::now().time_since_epoch();
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}

inline void writeDefinitions(Runner& runner) {
    const file::FileHeader file_header{{file::MAGIC[0], file::MAGIC[1], file::MAGIC[2], file::MAGIC[3]}, file::FORMAT_VERSION,
                                       static_cast<uint16_t>(sizeof(file::RecordHeader))};
    writeBytes(runner, &file_header, sizeof(file_header));
    writeFixedRecord(runner, file::RecordKind::BEGIN_RUN,
                     file::BeginRunBody{readCurrentMilliseconds(), static_cast<uint32_t>(runner.tests.size()),
                                        static_cast<uint32_t>(runner.suites.size())});
    for (const SuiteResult& suite : runner.suites) {
        const file::DefineSuiteBody body{suite.suite_index, 0};
        if (beginRecord(runner, file::RecordKind::DEFINE_SUITE, &body, sizeof(body))) {
            appendText(runner, suite.name);
            finishRecord(runner);
        }
    }
    for (size_t index = 0; index < runner.case_groups.size(); ++index) {
        const CaseGroupResult& group = runner.case_groups[index];
        file::DefineCaseGroupBody body{static_cast<uint32_t>(index), group.first_test_index, group.case_count, group.excluded_count,
                                       group.location.line, group.axis_count, {}};
        for (uint32_t axis = 0; axis < group.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
            body.axis_value_counts[axis] = static_cast<uint16_t>(group.axis_values[axis].length);
        }
        if (beginRecord(runner, file::RecordKind::DEFINE_CASE_GROUP, &body, sizeof(body))) {
            appendText(runner, group.id);
            appendText(runner, group.summary);
            appendText(runner, group.location.file);
            for (uint32_t axis = 0; axis < group.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
                appendText(runner, group.axis_names[axis]);
            }
            for (uint32_t axis = 0; axis < group.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
                for (size_t row = 0; row < group.axis_values[axis].length; ++row) {
                    appendText(runner, group.axis_values[axis].pointer[row]);
                }
            }
            finishRecord(runner);
        }
    }
    for (size_t index = 0; index < runner.tests.size(); ++index) {
        const TestResult& test = runner.tests[index];
        file::DefineTestBody body{test.suite_mask, static_cast<uint32_t>(index), test.target_test_index, test.location.line, test.kind, {},
                                  test.case_group_index, {}, 0};
        std::memcpy(body.axis_value_indices, test.axis_value_indices, sizeof(body.axis_value_indices));
        if (beginRecord(runner, file::RecordKind::DEFINE_TEST, &body, sizeof(body))) {
            appendText(runner, test.id);
            appendText(runner, test.summary);
            appendText(runner, test.location.file);
            finishRecord(runner);
        }
    }
    for (size_t index = 0; index < runner.scenarios.size(); ++index) {
        const ScenarioResult& scenario = runner.scenarios[index];
        const file::DefineScenarioBody body{static_cast<uint32_t>(index), scenario.test_index, scenario.number.values[0], scenario.location.line,
                                            scenario.call_location.line, 0};
        if (beginRecord(runner, file::RecordKind::DEFINE_SCENARIO, &body, sizeof(body))) {
            appendText(runner, scenario.name);
            appendText(runner, scenario.location.file);
            appendText(runner, scenario.call_location.file);
            finishRecord(runner);
        }
    }
    for (size_t index = 0; index < runner.pre_conditions.size(); ++index) {
        const PreConditionResult& pre_condition = runner.pre_conditions[index];
        writeFixedRecord(runner, file::RecordKind::DEFINE_PRE_CONDITION,
                         file::DefinePreConditionBody{pre_condition.number, static_cast<uint32_t>(index), pre_condition.test_index,
                                                      pre_condition.target_test_index, pre_condition.parent_index, pre_condition.scenario_index});
    }
    for (size_t index = 0; index < runner.steps.size(); ++index) {
        const StepResult& step = runner.steps[index];
        const file::DefineStepBody body{step.number, static_cast<uint32_t>(index), step.test_index, step.parent_index, step.location.line, step.scenario_index};
        if (beginRecord(runner, file::RecordKind::DEFINE_STEP, &body, sizeof(body))) {
            appendText(runner, step.description);
            finishRecord(runner);
        }
    }
    for (size_t index = 0; index < runner.criterias.size(); ++index) {
        const CriteriaResult& criteria = runner.criterias[index];
        const file::DefineCriteriaBody body{criteria.number,           static_cast<uint32_t>(index), criteria.test_index,
                                            criteria.parent_index,     criteria.location.line,      criteria.type,
                                            {},                        criteria.scenario_index,     0};
        if (beginRecord(runner, file::RecordKind::DEFINE_CRITERIA, &body, sizeof(body))) {
            appendText(runner, criteria.description);
            finishRecord(runner);
        }
    }
}

inline void writeStatus(Runner& runner, file::RecordKind kind, uint32_t index, uint8_t status) {
    if (runner.output_file != nullptr) {
        writeFixedRecord(runner, kind, file::ChangeStatusBody{index, status, {}});
    }
}

inline void writeTestStatus(Runner& runner, uint32_t test_index) {
    writeStatus(runner, file::RecordKind::CHANGE_TEST_STATUS, test_index, static_cast<uint8_t>(runner.tests[test_index].status));
}

inline void writeStepStatus(Runner& runner, uint32_t step_index) {
    writeStatus(runner, file::RecordKind::CHANGE_STEP_STATUS, step_index, static_cast<uint8_t>(runner.steps[step_index].status));
}

constexpr size_t CRITERIA_VALUE_COUNT{4};

inline void writeRaw(Runner& runner, const void* data, size_t length) {
    if (runner.write_code != ErrorCode::SUCCESS || length == 0) {
        return;
    }
    if (runner.output_file == nullptr || std::fwrite(data, 1, length, runner.output_file) != length) {
        runner.write_code = ErrorCode::FILE_WRITE_FAILED;
    }
}

// Value texts have no length limit, so this record is written in pieces straight from the values (a string still
// points at the user's text) and flushed once at the end. A reader waits on the length header until it is whole.
inline void writeCriteriaStatus(Runner& runner, uint32_t criteria_index, const CriteriaValue* values) {
    if (runner.output_file == nullptr || runner.write_code != ErrorCode::SUCCESS) {
        return;
    }
    const CriteriaResult& criteria = runner.criterias[criteria_index];
    const file::ChangeCriteriaStatusBody body{criteria_index, criteria.step_index, criteria.status, {}};
    uint32_t lengths[CRITERIA_VALUE_COUNT]{};
    size_t length = sizeof(file::RecordHeader) + sizeof(body);
    for (size_t index = 0; index < CRITERIA_VALUE_COUNT; ++index) {
        const size_t value_length = values == nullptr ? 0 : measureValue(values[index]);
        if (value_length > UINT32_MAX - length) {
            runner.write_code = ErrorCode::FILE_WRITE_FAILED;
            return;
        }
        lengths[index] = static_cast<uint32_t>(value_length);
        length += sizeof(uint32_t) + value_length;
    }
    const size_t aligned = alignRecord(length);
    if (aligned > UINT32_MAX) {
        runner.write_code = ErrorCode::FILE_WRITE_FAILED;
        return;
    }
    const file::RecordHeader header{static_cast<uint32_t>(aligned), file::RecordKind::CHANGE_CRITERIA_STATUS, 0};
    writeRaw(runner, &header, sizeof(header));
    writeRaw(runner, &body, sizeof(body));
    for (size_t index = 0; index < CRITERIA_VALUE_COUNT; ++index) {
        writeRaw(runner, &lengths[index], sizeof(lengths[index]));
        if (values != nullptr) {
            forEachValuePiece(values[index], [&runner](const char* piece, size_t piece_length) { writeRaw(runner, piece, piece_length); });
        }
    }
    constexpr uint8_t PADDING[file::RECORD_ALIGNMENT]{};
    writeRaw(runner, PADDING, aligned - length);
    if (runner.write_code == ErrorCode::SUCCESS && std::fflush(runner.output_file) != 0) {
        runner.write_code = ErrorCode::FILE_WRITE_FAILED;
    }
}

inline void writeEndRun(Runner& runner, const RunSummary& summary) {
    if (runner.output_file == nullptr) {
        return;
    }
    const ExitCode exit_code = summary.failed_count == 0 ? ExitCode::ALL_PASSED : ExitCode::SOME_FAILED;
    writeFixedRecord(runner, file::RecordKind::END_RUN, file::EndRunBody{summary.passed_count, summary.failed_count, exit_code, 0});
}

// A scenario called twice in one test has two items per definition; the call tells them apart.
inline uint32_t findItemIndex(const std::vector<const Definition*>& definitions, const std::vector<const Definition*>& calls, uint32_t first_index,
                              uint32_t count, const Definition& definition, const Definition* call) {
    for (uint32_t index = first_index; index < first_index + count; ++index) {
        if (definitions[index] == &definition && calls[index] == call) {
            return index;
        }
    }
    return INVALID_INDEX;
}

inline void finishStep(RunContext& context) {
    if (context.step_index == INVALID_INDEX) {
        return;
    }
    Runner& runner = accessRunner();
    runner.steps[context.step_index].status = context.has_step_failed ? StepStatus::FAIL : StepStatus::SUCCESS;
    writeStepStatus(runner, context.step_index);
}

inline void enterStep(RunContext& context, const Definition& definition) {
    finishStep(context);
    Runner& runner = accessRunner();
    const TestResult& test = runner.tests[context.test_index];
    context.step_index = findItemIndex(runner.step_definitions, runner.step_calls, test.first_step_index, test.step_count, definition, context.call);
    context.has_step_failed = false;
    if (context.step_index != INVALID_INDEX) {
        runner.steps[context.step_index].status = StepStatus::DOING;
        writeStepStatus(runner, context.step_index);
    }
}

inline void markFailure(RunContext& context) {
    context.has_step_failed = true;
    context.has_test_failed = true;
}

inline CriteriaResult* findCriteria(const RunContext& context, const Definition& definition) {
    Runner& runner = accessRunner();
    if (context.test_index >= runner.tests.size()) {
        return nullptr;
    }
    const TestResult& test = runner.tests[context.test_index];
    const uint32_t index =
        findItemIndex(runner.criteria_definitions, runner.criteria_calls, test.first_criteria_index, test.criteria_count, definition, context.call);
    return index == INVALID_INDEX ? nullptr : &runner.criterias[index];
}

// Copies a string value into the value buffer so that it outlives the user's string (DSN-27). When the buffer is
// short, the copy ends at a UTF-8 character boundary and the run is marked as having a full value buffer.
inline CriteriaValue keepValue(Runner& runner, const CriteriaValue& value) {
    CriteriaValue kept = value;
    if (value.kind != ValueKind::IS_TEXT) {
        return kept;
    }
    const size_t room = runner.value_buffer.size() - runner.value_buffer_used;
    size_t length = value.text.length;
    if (length > room) {
        length = room;
        while (length > 0 && (static_cast<uint8_t>(value.text.pointer[length]) & 0xC0u) == 0x80u) {
            --length;
        }
        kept.is_truncated = true;
        runner.is_value_buffer_full = true;
    }
    char* destination = runner.value_buffer.data() + runner.value_buffer_used;
    if (length > 0) {
        std::memcpy(destination, value.text.pointer, length);
    }
    kept.text = StringView{destination, length};
    runner.value_buffer_used += length;
    return kept;
}

// values holds actual, expected, expected2 and delta. They are described only when they are recorded: always for a
// failure, and for a pass only when keep_values is on.
inline bool finishCriteria(RunContext& context, CriteriaResult* criteria, const CriteriaValue (&values)[CRITERIA_VALUE_COUNT],
                           bool is_passed) {
    if (criteria != nullptr) {
        Runner& runner = accessRunner();
        criteria->status = is_passed ? CriteriaStatus::SUCCESS : CriteriaStatus::FAIL;
        criteria->step_index = context.step_index;
        if (!is_passed) {
            criteria->actual = keepValue(runner, values[0]);
            criteria->expected = keepValue(runner, values[1]);
            criteria->expected2 = keepValue(runner, values[2]);
            criteria->delta = keepValue(runner, values[3]);
        }
        const bool has_values = !is_passed || runner.keep_values;
        writeCriteriaStatus(runner, static_cast<uint32_t>(criteria - runner.criterias.data()), has_values ? values : nullptr);
    }
    if (!is_passed) {
        markFailure(context);
    }
    return is_passed;
}

inline bool isRecordingValues(bool is_passed) {
    return !is_passed || accessRunner().keep_values;
}

inline bool isTestSucceeded(const Definition* definition) {
    const Runner& runner = accessRunner();
    const uint32_t index = findTestIndex(runner, definition);
    return index != INVALID_INDEX && runner.tests[index].status == TestStatus::SUCCESS;
}

inline void provideEnvironment(const Definition* definition, ReleaseFunction release) {
    Runner& runner = accessRunner();
    const uint32_t index = findTestIndex(runner, definition);
    if (index == INVALID_INDEX || runner.has_environment[index] != 0) {
        return;
    }
    runner.has_environment[index] = 1;
    runner.releases.push_back(release);
}

inline void releaseEnvironments(Runner& runner) {
    while (!runner.releases.empty()) {
        const ReleaseFunction release = runner.releases.back();
        runner.releases.pop_back();
        release();
    }
}

// An environment lives in a typed global per test, so the runner never allocates or placement-constructs user
// types. Release functions are called in reverse order of creation after the last test.
template <typename Value, const Definition* OWNER>
inline std::optional<Value> environment_storage{};

template <typename Value, const Definition* OWNER>
void releaseEnvironment() {
    environment_storage<Value, OWNER>.reset();
}

template <typename Value, const Definition* TARGET_DEFINITION>
struct Environment {
    static constexpr const Definition* TARGET = TARGET_DEFINITION;
    bool is_satisfied;

    Value& value() const {
        return *environment_storage<Value, TARGET_DEFINITION>;
    }

    static Environment acquire() {
        const bool has_value = environment_storage<Value, TARGET_DEFINITION>.has_value();
        return Environment{isTestSucceeded(TARGET_DEFINITION) && has_value};
    }
};

template <const Definition* TARGET_DEFINITION>
struct Environment<void, TARGET_DEFINITION> {
    static constexpr const Definition* TARGET = TARGET_DEFINITION;
    bool is_satisfied;

    static Environment acquire() {
        return Environment{isTestSucceeded(TARGET_DEFINITION)};
    }
};

template <typename Signature> struct EnvironmentOf;
template <> struct EnvironmentOf<void()> { using Type = void; };
template <typename Value> struct EnvironmentOf<void(Value)> { using Type = Value; };

template <typename Value, const Definition* SELF>
struct Success {
    template <typename Given>
    void operator()(Given&& given) const {
        environment_storage<Value, SELF>.emplace(std::forward<Given>(given));
        provideEnvironment(SELF, &releaseEnvironment<Value, SELF>);
    }
};

template <const Definition* SELF>
struct Success<void, SELF> {
    void operator()() const {}
};

class StepScope {
public:
    StepScope(RunContext& context, const Definition& definition) {
        enterStep(context, definition);
    }

    explicit operator bool() const {
        return false;
    }
};

inline bool reportPreCondition(RunContext& context, const Definition& definition, bool is_satisfied) {
    Runner& runner = accessRunner();
    if (context.test_index < runner.tests.size()) {
        const TestResult& test = runner.tests[context.test_index];
        const uint32_t index =
            findItemIndex(runner.pre_condition_definitions, runner.pre_condition_calls, test.first_pre_condition_index, test.pre_condition_count,
                          definition, context.call);
        if (index != INVALID_INDEX) {
            runner.pre_conditions[index].status = is_satisfied ? CriteriaStatus::SUCCESS : CriteriaStatus::FAIL;
            writeStatus(runner, file::RecordKind::CHANGE_PRE_CONDITION_STATUS, index, static_cast<uint8_t>(runner.pre_conditions[index].status));
        }
    }
    if (!is_satisfied) {
        markFailure(context);
    }
    return is_satisfied;
}

template <typename Value, typename = void>
struct HasTextData : std::false_type {};

template <typename Value>
struct HasTextData<Value, std::void_t<decltype(std::declval<const Value&>().data()), decltype(std::declval<const Value&>().size())>>
    : std::is_convertible<decltype(std::declval<const Value&>().data()), const char*> {};

template <typename Value>
using PlainType = std::remove_cv_t<std::remove_reference_t<Value>>;

template <typename Value>
constexpr bool IS_CHARACTER_TEXT =
    (std::is_array_v<PlainType<Value>> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<PlainType<Value>>>, char>) ||
    (std::is_pointer_v<PlainType<Value>> && std::is_same_v<std::remove_cv_t<std::remove_pointer_t<PlainType<Value>>>, char>);

template <typename Value>
constexpr bool IS_INTEGER = std::is_integral_v<PlainType<Value>> && !std::is_same_v<PlainType<Value>, bool>;

template <typename Value>
StringView viewCharacterText(const Value& value) {
    if constexpr (std::is_array_v<PlainType<Value>>) {
        constexpr size_t EXTENT = std::extent_v<PlainType<Value>>;
        size_t length = 0;
        while (length < EXTENT && value[length] != '\0') {
            ++length;
        }
        return StringView{value, length};
    } else {
        return viewText(value);
    }
}

// kt_enum_name(value) is a user function found by argument dependent lookup when the template is instantiated.
template <typename Value, typename = void>
struct HasEnumName : std::false_type {};

template <typename Value>
struct HasEnumName<Value, std::void_t<decltype(kt_enum_name(std::declval<Value>()))>>
    : std::is_convertible<decltype(kt_enum_name(std::declval<Value>())), const char*> {};

template <typename Value>
CriteriaValue describeInteger(Value value, ValueKind signed_kind, ValueKind unsigned_kind) {
    CriteriaValue described{};
    described.byte_size = static_cast<uint32_t>(sizeof(Value));
    if constexpr (std::is_signed_v<Value>) {
        const auto signed_value = static_cast<int64_t>(value);
        std::memcpy(&described.bits, &signed_value, sizeof(described.bits));
        described.kind = signed_kind;
    } else {
        described.bits = static_cast<uint64_t>(value);
        described.kind = unsigned_kind;
    }
    return described;
}

inline CriteriaValue describeText(StringView text) {
    CriteriaValue described{};
    if (text.pointer == nullptr) {
        described.kind = ValueKind::IS_NULL_POINTER;
        return described;
    }
    described.kind = ValueKind::IS_TEXT;
    described.text = text;
    return described;
}

// Describes a value without copying it: a string still points at the user's text until keepValue copies it.
template <typename Value>
CriteriaValue describeValue(const Value& value) {
    using Plain = PlainType<Value>;
    CriteriaValue described{};
    if constexpr (std::is_same_v<Plain, bool>) {
        described.kind = ValueKind::IS_BOOLEAN;
        described.bits = value ? 1u : 0u;
    } else if constexpr (std::is_same_v<Plain, std::nullptr_t>) {
        described.kind = ValueKind::IS_NULL_POINTER;
    } else if constexpr (IS_INTEGER<Plain>) {
        described = describeInteger(value, ValueKind::IS_SIGNED, ValueKind::IS_UNSIGNED);
    } else if constexpr (std::is_floating_point_v<Plain>) {
        const auto number = static_cast<double>(value);
        described.kind = ValueKind::IS_FLOATING;
        described.byte_size = static_cast<uint32_t>(sizeof(Plain));
        std::memcpy(&described.bits, &number, sizeof(described.bits));
    } else if constexpr (std::is_enum_v<Plain>) {
        described = describeInteger(static_cast<std::underlying_type_t<Plain>>(value), ValueKind::IS_ENUM_SIGNED, ValueKind::IS_ENUM_UNSIGNED);
        if constexpr (HasEnumName<Plain>::value) {
            described.enum_name = kt_enum_name(value);
        }
    } else if constexpr (IS_CHARACTER_TEXT<Plain>) {
        described = describeText(viewCharacterText(value));
    } else if constexpr (std::is_pointer_v<Plain>) {
        described.kind = ValueKind::IS_POINTER;
        described.bits = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(value));
    } else if constexpr (HasTextData<Plain>::value) {
        described = describeText(StringView{value.data(), static_cast<size_t>(value.size())});
        if (described.kind == ValueKind::IS_NULL_POINTER) {
            described = describeText(StringView{"", 0});
        }
    } else {
        described.kind = ValueKind::IS_OPAQUE;
        described.byte_size = static_cast<uint32_t>(sizeof(Plain));
    }
    return described;
}

template <typename Value>
CriteriaValue describeValue(const Hex<Value>& value) {
    CriteriaValue described = describeValue(value.value);
    described.base = NumberBase::IS_HEXADECIMAL;
    return described;
}

template <typename Value>
const Value& unwrapValue(const Value& value) {
    return value;
}

template <typename Value>
const Value& unwrapValue(const Hex<Value>& value) {
    return value.value;
}

// Comparing integers of different signedness directly would convert -1 to a huge unsigned value and would make
// the user's build fail with -Wsign-compare inside this header.
template <typename Left, typename Right>
constexpr bool isLessInteger(Left left, Right right) {
    if constexpr (std::is_signed_v<Left> && std::is_signed_v<Right>) {
        return static_cast<long long>(left) < static_cast<long long>(right);
    } else if constexpr (!std::is_signed_v<Left> && !std::is_signed_v<Right>) {
        return static_cast<unsigned long long>(left) < static_cast<unsigned long long>(right);
    } else if constexpr (std::is_signed_v<Left>) {
        return left < 0 || static_cast<unsigned long long>(left) < static_cast<unsigned long long>(right);
    } else {
        return right >= 0 && static_cast<unsigned long long>(left) < static_cast<unsigned long long>(right);
    }
}

template <typename Left, typename Right>
constexpr bool isEqualInteger(Left left, Right right) {
    return !isLessInteger(left, right) && !isLessInteger(right, left);
}

template <typename Left, typename Right>
bool isEqualValue(const Left& left, const Right& right) {
    if constexpr (IS_CHARACTER_TEXT<Left> && IS_CHARACTER_TEXT<Right>) {
        const StringView left_text = viewCharacterText(left);
        const StringView right_text = viewCharacterText(right);
        if (left_text.pointer == nullptr || right_text.pointer == nullptr) {
            return left_text.pointer == right_text.pointer;
        }
        return isSameText(left_text, right_text);
    } else if constexpr (IS_INTEGER<Left> && IS_INTEGER<Right>) {
        return isEqualInteger(left, right);
    } else {
        return static_cast<bool>(left == right);
    }
}

template <typename Left, typename Right>
bool isLessValue(const Left& left, const Right& right) {
    if constexpr (IS_INTEGER<Left> && IS_INTEGER<Right>) {
        return isLessInteger(left, right);
    } else {
        return static_cast<bool>(left < right);
    }
}

template <typename Left, typename Right>
bool isNoMoreValue(const Left& left, const Right& right) {
    return isLessValue(left, right) || isEqualValue(left, right);
}

template <typename Value>
bool isNotANumber(const Value& value) {
    if constexpr (std::is_floating_point_v<PlainType<Value>>) {
        return !(value == value);
    } else {
        return false;
    }
}

template <typename Actual, typename Expected, typename Delta>
bool isNearValue(const Actual& actual, const Expected& expected, const Delta& delta, bool is_strict) {
    if (isNotANumber(actual) || isNotANumber(expected) || isNotANumber(delta)) {
        return false;
    }
    if constexpr (IS_INTEGER<Actual> && IS_INTEGER<Expected> && IS_INTEGER<Delta>) {
        if (isLessInteger(delta, 0)) {
            return false;
        }
        const auto actual_bits = static_cast<unsigned long long>(actual);
        const auto expected_bits = static_cast<unsigned long long>(expected);
        const unsigned long long difference = isLessInteger(actual, expected) ? expected_bits - actual_bits : actual_bits - expected_bits;
        const auto limit = static_cast<unsigned long long>(delta);
        return is_strict ? difference < limit : difference <= limit;
    } else if constexpr (std::is_arithmetic_v<PlainType<Actual>> && std::is_arithmetic_v<PlainType<Expected>> &&
                         std::is_arithmetic_v<PlainType<Delta>>) {
        const auto actual_value = static_cast<long double>(actual);
        const auto expected_value = static_cast<long double>(expected);
        const auto limit = static_cast<long double>(delta);
        const long double difference = actual_value > expected_value ? actual_value - expected_value : expected_value - actual_value;
        return is_strict ? difference < limit : difference <= limit;
    } else {
        const auto difference = actual > expected ? actual - expected : expected - actual;
        return static_cast<bool>(is_strict ? difference < delta : difference <= delta);
    }
}

inline bool checkTrue(RunContext& context, const Definition& definition, bool value) {
    CriteriaValue values[CRITERIA_VALUE_COUNT]{};
    if (isRecordingValues(value)) {
        values[0] = describeValue(value);
        values[1] = describeValue(true);
    }
    return finishCriteria(context, findCriteria(context, definition), values, value);
}

inline bool checkFalse(RunContext& context, const Definition& definition, bool value) {
    CriteriaValue values[CRITERIA_VALUE_COUNT]{};
    if (isRecordingValues(!value)) {
        values[0] = describeValue(value);
        values[1] = describeValue(false);
    }
    return finishCriteria(context, findCriteria(context, definition), values, !value);
}

template <typename Actual, typename Expected>
bool finishComparison(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected, bool is_passed) {
    CriteriaValue values[CRITERIA_VALUE_COUNT]{};
    if (isRecordingValues(is_passed)) {
        values[0] = describeValue(actual);
        values[1] = describeValue(expected);
    }
    return finishCriteria(context, findCriteria(context, definition), values, is_passed);
}

template <typename Actual, typename Expected>
bool checkEqual(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, isEqualValue(unwrapValue(actual), unwrapValue(expected)));
}

template <typename Actual, typename Expected>
bool checkNotEqual(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, !isEqualValue(unwrapValue(actual), unwrapValue(expected)));
}

template <typename Actual, typename Expected>
bool checkLargerThan(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, isLessValue(unwrapValue(expected), unwrapValue(actual)));
}

template <typename Actual, typename Expected>
bool checkSmallerThan(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, isLessValue(unwrapValue(actual), unwrapValue(expected)));
}

template <typename Actual, typename Expected>
bool checkNoLessThan(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, isNoMoreValue(unwrapValue(expected), unwrapValue(actual)));
}

template <typename Actual, typename Expected>
bool checkNoMoreThan(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected) {
    return finishComparison(context, definition, actual, expected, isNoMoreValue(unwrapValue(actual), unwrapValue(expected)));
}

template <typename Actual, typename Low, typename High>
bool finishRange(RunContext& context, const Definition& definition, const Actual& actual, const Low& low, const High& high, bool is_passed) {
    CriteriaValue values[CRITERIA_VALUE_COUNT]{};
    if (isRecordingValues(is_passed)) {
        values[0] = describeValue(actual);
        values[1] = describeValue(low);
        values[2] = describeValue(high);
    }
    return finishCriteria(context, findCriteria(context, definition), values, is_passed);
}

template <typename Actual, typename Low, typename High>
bool checkInOpenRange(RunContext& context, const Definition& definition, const Actual& actual, const Low& low, const High& high) {
    const auto& value = unwrapValue(actual);
    return finishRange(context, definition, actual, low, high,
                       isLessValue(unwrapValue(low), value) && isLessValue(value, unwrapValue(high)));
}

template <typename Actual, typename Low, typename High>
bool checkInClosedRange(RunContext& context, const Definition& definition, const Actual& actual, const Low& low, const High& high) {
    const auto& value = unwrapValue(actual);
    return finishRange(context, definition, actual, low, high,
                       isNoMoreValue(unwrapValue(low), value) && isNoMoreValue(value, unwrapValue(high)));
}

template <typename Actual, typename Low, typename High>
bool checkInHalfOpenRange(RunContext& context, const Definition& definition, const Actual& actual, const Low& low, const High& high) {
    const auto& value = unwrapValue(actual);
    return finishRange(context, definition, actual, low, high,
                       isNoMoreValue(unwrapValue(low), value) && isLessValue(value, unwrapValue(high)));
}

template <typename Actual, typename Low, typename High>
bool checkInHalfClosedRange(RunContext& context, const Definition& definition, const Actual& actual, const Low& low, const High& high) {
    const auto& value = unwrapValue(actual);
    return finishRange(context, definition, actual, low, high,
                       isLessValue(unwrapValue(low), value) && isNoMoreValue(value, unwrapValue(high)));
}

template <typename Actual, typename Expected, typename Delta>
bool finishNear(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected, const Delta& delta,
                bool is_passed) {
    CriteriaValue values[CRITERIA_VALUE_COUNT]{};
    if (isRecordingValues(is_passed)) {
        values[0] = describeValue(actual);
        values[1] = describeValue(expected);
        values[3] = describeValue(delta);
    }
    return finishCriteria(context, findCriteria(context, definition), values, is_passed);
}

template <typename Actual, typename Expected, typename Delta>
bool checkNear(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected, const Delta& delta) {
    return finishNear(context, definition, actual, expected, delta,
                      isNearValue(unwrapValue(actual), unwrapValue(expected), unwrapValue(delta), false));
}

template <typename Actual, typename Expected, typename Delta>
bool checkStrictlyNear(RunContext& context, const Definition& definition, const Actual& actual, const Expected& expected, const Delta& delta) {
    return finishNear(context, definition, actual, expected, delta,
                      isNearValue(unwrapValue(actual), unwrapValue(expected), unwrapValue(delta), true));
}

inline bool callBody(TestBody body, RunContext& context) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
        body(context);
    } catch (...) {
        markFailure(context);
        return true;
    }
#else
    body(context);
#endif
    return false;
}

enum class FailureReason : uint8_t {
    NONE = 0,
    CRITERIA = 1,
    PRE_CONDITION = 2,
    MISSING_ENVIRONMENT = 3,
    EXCEPTION = 4,
    TARGET_FAILED = 5,
};

inline FailureReason findFailureReason(const Runner& runner, uint32_t test_index) {
    const TestResult& test = runner.tests[test_index];
    for (uint32_t index = test.first_pre_condition_index; index < test.first_pre_condition_index + test.pre_condition_count; ++index) {
        if (runner.pre_conditions[index].status == CriteriaStatus::FAIL) {
            return FailureReason::PRE_CONDITION;
        }
    }
    for (uint32_t index = test.first_criteria_index; index < test.first_criteria_index + test.criteria_count; ++index) {
        if (runner.criterias[index].status == CriteriaStatus::FAIL) {
            return FailureReason::CRITERIA;
        }
    }
    return FailureReason::NONE;
}

inline void runOne(Runner& runner, uint32_t test_index) {
    TestResult& test = runner.tests[test_index];
    const Definition& definition = *runner.test_definitions[test_index];
    if (test.kind == TestKind::POST_CONDITION) {
        const uint32_t target = test.target_test_index;
        if (target == INVALID_INDEX || runner.tests[target].status != TestStatus::SUCCESS) {
            test.status = TestStatus::FAIL;
            runner.failure_reasons[test_index] = static_cast<uint8_t>(FailureReason::TARGET_FAILED);
            writeTestStatus(runner, test_index);
            return;
        }
    }
    test.status = TestStatus::RUNNING;
    writeTestStatus(runner, test_index);
    RunContext context{test_index, INVALID_INDEX, false, false, nullptr, {}};
    std::memcpy(context.case_rows, test.axis_value_indices, sizeof(context.case_rows));
    const bool is_thrown = definition.body != nullptr && callBody(definition.body, context);
    finishStep(context);
    const bool is_missing_environment = definition.has_environment && runner.has_environment[test_index] == 0;
    FailureReason reason = FailureReason::NONE;
    if (is_thrown) {
        reason = FailureReason::EXCEPTION;
    } else if (context.has_test_failed) {
        reason = findFailureReason(runner, test_index);
    } else if (is_missing_environment) {
        reason = FailureReason::MISSING_ENVIRONMENT;
    }
    const bool is_failed = context.has_test_failed || is_missing_environment || is_thrown;
    runner.failure_reasons[test_index] = static_cast<uint8_t>(reason);
    test.status = is_failed ? TestStatus::FAIL : TestStatus::SUCCESS;
    writeTestStatus(runner, test_index);
}

inline RunSummary summarizeTests(const Runner& runner) {
    RunSummary summary{};
    for (size_t index = 0; index < runner.tests.size(); ++index) {
        if (runner.is_selected[index] == 0) {
            continue;
        }
        ++summary.total_count;
        if (runner.tests[index].status == TestStatus::SUCCESS) {
            ++summary.passed_count;
        } else {
            ++summary.failed_count;
        }
    }
    return summary;
}

template <typename Value>
Span<Value> viewItems(const std::vector<Value>& items) {
    return Span<Value>{items.data(), items.size()};
}

inline Results viewRunnerResults(const Runner& runner) {
    return Results{viewItems(runner.tests),  viewItems(runner.pre_conditions), viewItems(runner.steps),
                   viewItems(runner.criterias), viewItems(runner.suites),     viewItems(runner.case_groups),
                   viewItems(runner.scenarios), runner.is_value_buffer_full};
}

constexpr uint32_t MAX_ARGUMENT_LENGTH{4096};

constexpr const char* CRITERIA_TYPE_NAMES[] = {
    "IS_TRUE",         "IS_FALSE",        "IS_EQUAL",         "IS_NOT_EQUAL",        "IS_LARGER_THAN",
    "IS_SMALLER_THAN", "IS_NO_LESS_THAN", "IS_NO_MORE_THAN",  "IN_OPEN_RANGE",       "IN_CLOSED_RANGE",
    "IN_HALF_OPEN_RANGE", "IN_HALF_CLOSED_RANGE", "IS_NEAR", "IS_STRICTLY_NEAR",
};

inline const char* nameCriteriaType(CriteriaType type) {
    const auto index = static_cast<size_t>(type);
    return index < sizeof(CRITERIA_TYPE_NAMES) / sizeof(CRITERIA_TYPE_NAMES[0]) ? CRITERIA_TYPE_NAMES[index] : "UNKNOWN";
}

struct TextOutput {
    std::FILE* stream;
    char* buffer;
    size_t capacity;
    size_t length;
};

inline TextOutput toStream(std::FILE* stream) {
    return TextOutput{stream, nullptr, 0, 0};
}

inline TextOutput toBuffer(std::vector<char>& buffer) {
    TextOutput output{nullptr, buffer.data(), buffer.size(), 0};
    if (output.capacity > 0) {
        output.buffer[0] = '\0';
    }
    return output;
}

inline void putBytes(TextOutput& output, const char* text, size_t length) {
    if (length == 0) {
        return;
    }
    if (output.stream != nullptr) {
        std::fwrite(text, 1, length, output.stream);
        return;
    }
    if (output.capacity == 0) {
        return;
    }
    const size_t room = output.capacity - 1 - output.length;
    const size_t copied = length < room ? length : room;
    std::memcpy(output.buffer + output.length, text, copied);
    output.length += copied;
    output.buffer[output.length] = '\0';
}

inline void putText(TextOutput& output, const char* text) {
    putBytes(output, text, std::strlen(text));
}

inline void putView(TextOutput& output, StringView text) {
    putBytes(output, text.pointer, text.length);
}

inline void putUnsigned(TextOutput& output, uint32_t value) {
    char digits[16];
    const int length = std::snprintf(digits, sizeof(digits), "%u", value);
    putBytes(output, digits, length < 0 ? 0 : static_cast<size_t>(length));
}

inline void putQuoted(TextOutput& output, StringView text) {
    putText(output, "\"");
    putView(output, text);
    putText(output, "\"");
}

inline void putNumber(TextOutput& output, const Number& number) {
    for (uint32_t depth = 0; depth < number.depth && depth < MAX_NUMBER_DEPTH; ++depth) {
        if (depth > 0) {
            putText(output, ".");
        }
        putUnsigned(output, number.values[depth]);
    }
}

inline void putLocation(TextOutput& output, const SourceLocation& location) {
    putText(output, " at ");
    putView(output, location.file);
    putText(output, ":");
    putUnsigned(output, location.line);
}

inline void putValueField(TextOutput& output, const char* name, const CriteriaValue& value) {
    putText(output, " ");
    putText(output, name);
    putText(output, "=");
    forEachValuePiece(value, [&output](const char* piece, size_t length) { putBytes(output, piece, length); });
}

inline void putCriteriaValues(TextOutput& output, const CriteriaResult& criteria) {
    putText(output, " ");
    switch (criteria.type) {
    case CriteriaType::IN_OPEN_RANGE:
    case CriteriaType::IN_CLOSED_RANGE:
    case CriteriaType::IN_HALF_OPEN_RANGE:
    case CriteriaType::IN_HALF_CLOSED_RANGE:
        putValueField(output, "low", criteria.expected);
        putValueField(output, "high", criteria.expected2);
        break;
    case CriteriaType::IS_NEAR:
    case CriteriaType::IS_STRICTLY_NEAR:
        putValueField(output, "expected", criteria.expected);
        putValueField(output, "delta", criteria.delta);
        break;
    case CriteriaType::IS_TRUE:
    case CriteriaType::IS_FALSE:
    case CriteriaType::IS_EQUAL:
    case CriteriaType::IS_NOT_EQUAL:
    case CriteriaType::IS_LARGER_THAN:
    case CriteriaType::IS_SMALLER_THAN:
    case CriteriaType::IS_NO_LESS_THAN:
    case CriteriaType::IS_NO_MORE_THAN:
        putValueField(output, "expected", criteria.expected);
        break;
    }
    putValueField(output, "actual", criteria.actual);
    putText(output, "\n");
}

inline void putScenarioLine(TextOutput& output, const Runner& runner, uint32_t scenario_index, bool has_location) {
    if (scenario_index == INVALID_INDEX || scenario_index >= runner.scenarios.size()) {
        return;
    }
    const ScenarioResult& scenario = runner.scenarios[scenario_index];
    putText(output, "  SCENARIO ");
    putNumber(output, scenario.number);
    putText(output, " ");
    putView(output, scenario.name);
    if (has_location) {
        putLocation(output, scenario.call_location);
    }
    putText(output, "\n");
}

inline void putStepLine(TextOutput& output, const Runner& runner, uint32_t step_index) {
    if (step_index == INVALID_INDEX) {
        return;
    }
    const StepResult& step = runner.steps[step_index];
    putText(output, "  STEP ");
    putNumber(output, step.number);
    putText(output, " ");
    putQuoted(output, step.description);
    putText(output, "\n");
}

inline uint32_t findFailedCriteria(const Runner& runner, const TestResult& test) {
    for (uint32_t index = test.first_criteria_index; index < test.first_criteria_index + test.criteria_count; ++index) {
        if (runner.criterias[index].status == CriteriaStatus::FAIL) {
            return index;
        }
    }
    return INVALID_INDEX;
}

inline uint32_t findFailedPreCondition(const Runner& runner, const TestResult& test) {
    for (uint32_t index = test.first_pre_condition_index; index < test.first_pre_condition_index + test.pre_condition_count; ++index) {
        if (runner.pre_conditions[index].status == CriteriaStatus::FAIL) {
            return index;
        }
    }
    return INVALID_INDEX;
}

inline SourceLocation locateFailure(const Runner& runner, uint32_t test_index) {
    const TestResult& test = runner.tests[test_index];
    switch (static_cast<FailureReason>(runner.failure_reasons[test_index])) {
    case FailureReason::CRITERIA: {
        const uint32_t index = findFailedCriteria(runner, test);
        return index == INVALID_INDEX ? test.location : runner.criterias[index].location;
    }
    case FailureReason::PRE_CONDITION: {
        const uint32_t index = findFailedPreCondition(runner, test);
        return index == INVALID_INDEX ? test.location : locate(*runner.pre_condition_definitions[index]);
    }
    case FailureReason::MISSING_ENVIRONMENT:
    case FailureReason::EXCEPTION:
    case FailureReason::TARGET_FAILED:
    case FailureReason::NONE:
        break;
    }
    return test.location;
}

inline void putFailedCriteria(TextOutput& output, const Runner& runner, const TestResult& test) {
    const uint32_t index = findFailedCriteria(runner, test);
    if (index == INVALID_INDEX) {
        return;
    }
    const CriteriaResult& criteria = runner.criterias[index];
    putScenarioLine(output, runner, criteria.scenario_index, true);
    putStepLine(output, runner, criteria.step_index);
    putText(output, "  CRITERIA ");
    putNumber(output, criteria.number);
    putText(output, " ");
    putText(output, nameCriteriaType(criteria.type));
    putText(output, " ");
    putQuoted(output, criteria.description);
    putLocation(output, criteria.location);
    putText(output, "\n");
    putCriteriaValues(output, criteria);
}

inline void putFailedPreCondition(TextOutput& output, const Runner& runner, const TestResult& test) {
    const uint32_t index = findFailedPreCondition(runner, test);
    if (index == INVALID_INDEX) {
        return;
    }
    const PreConditionResult& pre_condition = runner.pre_conditions[index];
    putScenarioLine(output, runner, pre_condition.scenario_index, true);
    putText(output, "  PRE ");
    putNumber(output, pre_condition.number);
    if (pre_condition.target_test_index != INVALID_INDEX) {
        const TestResult& target = runner.tests[pre_condition.target_test_index];
        putText(output, " ");
        putView(output, target.id);
        putText(output, " ");
        putQuoted(output, target.summary);
    }
    putLocation(output, locate(*runner.pre_condition_definitions[index]));
    putText(output, "\n");
}

inline void putFailureBlock(TextOutput& output, const Runner& runner, uint32_t test_index) {
    const TestResult& test = runner.tests[test_index];
    putText(output, "FAIL ");
    putView(output, test.id);
    putText(output, test.kind == TestKind::POST_CONDITION ? " POST " : " ");
    putQuoted(output, test.summary);
    putText(output, "\n");
    switch (static_cast<FailureReason>(runner.failure_reasons[test_index])) {
    case FailureReason::CRITERIA:
        putFailedCriteria(output, runner, test);
        break;
    case FailureReason::PRE_CONDITION:
        putFailedPreCondition(output, runner, test);
        break;
    case FailureReason::MISSING_ENVIRONMENT:
        putText(output, "  MISSING_ENVIRONMENT test ended without KT_SUCCESS(value)");
        putLocation(output, test.location);
        putText(output, "\n");
        break;
    case FailureReason::EXCEPTION:
        putText(output, "  EXCEPTION test body threw");
        putLocation(output, test.location);
        putText(output, "\n");
        break;
    case FailureReason::TARGET_FAILED:
        putText(output, "  SKIPPED target failed\n");
        break;
    case FailureReason::NONE:
        break;
    }
}

inline void writeReport(std::FILE* stream, const Runner& runner, const RunSummary& summary) {
    TextOutput output = toStream(stream);
    putText(output, "RESULT total=");
    putUnsigned(output, summary.total_count);
    putText(output, " passed=");
    putUnsigned(output, summary.passed_count);
    putText(output, " failed=");
    putUnsigned(output, summary.failed_count);
    putText(output, "\n");
    if (runner.write_code != ErrorCode::SUCCESS) {
        putText(output, "WARNING cannot write output file\n");
    }
    for (const uint32_t test_index : runner.run_order) {
        if (runner.tests[test_index].status == TestStatus::FAIL) {
            putFailureBlock(output, runner, test_index);
        }
    }
    if (runner.is_value_buffer_full) {
        char size_text[MAX_NUMBER_TEXT_LENGTH];
        const int length = std::snprintf(size_text, sizeof(size_text), "%llu", static_cast<unsigned long long>(runner.value_buffer.size()));
        putText(output, "NOTE value buffer full (");
        putBytes(output, size_text, clampFormatted(length));
        putText(output, " bytes), raise RunOptions::value_buffer_bytes\n");
    }
    std::fflush(stream);
}

inline void putCasesLine(TextOutput& output, const CaseGroupResult& group) {
    putText(output, "CASES ");
    putView(output, group.id);
    putText(output, " axes=");
    for (uint32_t axis = 0; axis < group.axis_count && axis < MAX_CASE_AXIS_COUNT; ++axis) {
        if (axis > 0) {
            putText(output, ",");
        }
        putView(output, group.axis_names[axis]);
    }
    putText(output, " count=");
    putUnsigned(output, group.case_count);
    putText(output, " excluded=");
    putUnsigned(output, group.excluded_count);
    putText(output, "\n");
}

// The SCENARIO line of a call comes once, before the first listed line of that call.
inline void announceScenario(TextOutput& output, const Runner& runner, std::vector<uint8_t>& is_announced, uint32_t scenario_index) {
    if (scenario_index == INVALID_INDEX || is_announced[scenario_index] != 0) {
        return;
    }
    is_announced[scenario_index] = 1;
    putScenarioLine(output, runner, scenario_index, false);
}

inline void writeTestList(std::FILE* stream, const Runner& runner) {
    TextOutput output = toStream(stream);
    std::vector<uint8_t> is_announced(runner.scenarios.size(), 0);
    for (size_t test_index = 0; test_index < runner.tests.size(); ++test_index) {
        const TestResult& test = runner.tests[test_index];
        if (test.case_group_index != INVALID_INDEX && runner.case_groups[test.case_group_index].first_test_index == test_index) {
            putCasesLine(output, runner.case_groups[test.case_group_index]);
        }
        putText(output, "TEST ");
        putView(output, test.id);
        putText(output, test.kind == TestKind::POST_CONDITION ? " POST " : " ");
        putQuoted(output, test.summary);
        putText(output, "\n");
        for (uint32_t index = test.first_pre_condition_index; index < test.first_pre_condition_index + test.pre_condition_count; ++index) {
            const PreConditionResult& pre_condition = runner.pre_conditions[index];
            announceScenario(output, runner, is_announced, pre_condition.scenario_index);
            putText(output, "  PRE ");
            putNumber(output, pre_condition.number);
            if (pre_condition.target_test_index != INVALID_INDEX) {
                putText(output, " ");
                putView(output, runner.tests[pre_condition.target_test_index].id);
            }
            putText(output, "\n");
        }
        for (uint32_t index = test.first_step_index; index < test.first_step_index + test.step_count; ++index) {
            const StepResult& step = runner.steps[index];
            announceScenario(output, runner, is_announced, step.scenario_index);
            putText(output, "  STEP ");
            putNumber(output, step.number);
            putText(output, " ");
            putQuoted(output, step.description);
            putText(output, "\n");
        }
        for (uint32_t index = test.first_criteria_index; index < test.first_criteria_index + test.criteria_count; ++index) {
            const CriteriaResult& criteria = runner.criterias[index];
            announceScenario(output, runner, is_announced, criteria.scenario_index);
            putText(output, "  CRITERIA ");
            putNumber(output, criteria.number);
            putText(output, " ");
            putText(output, nameCriteriaType(criteria.type));
            putText(output, " ");
            putQuoted(output, criteria.description);
            putText(output, "\n");
        }
        for (uint32_t index = 0; index < runner.scenarios.size(); ++index) {
            if (runner.scenarios[index].test_index == test_index) {
                announceScenario(output, runner, is_announced, index);
            }
        }
    }
    size_t definition_index = 0;
    for (const SuiteResult& suite : runner.suites) {
        putText(output, "SUITE ");
        putView(output, suite.name);
        while (definition_index < runner.suite_definitions.size() &&
               isSameText(viewText(runner.suite_definitions[definition_index]->id), suite.name)) {
            const Definition& definition = *runner.suite_definitions[definition_index];
            for (uint32_t pattern = 0; pattern < definition.pattern_count; ++pattern) {
                putText(output, " ");
                putView(output, viewText(definition.patterns[pattern]));
            }
            ++definition_index;
        }
        putText(output, "\n");
    }
    std::fflush(stream);
}

struct ParsedArguments {
    RunOptions options;
    bool is_listing;
    int failed_position;
};

inline bool isOption(StringView argument, const char* name) {
    return isSameText(argument, viewText(name));
}

inline Result<ParsedArguments, ErrorCode> parseArguments(int argument_count, char** arguments) {
    ParsedArguments parsed{RunOptions{}, false, 0};
    for (int position = 1; position < argument_count; ++position) {
        const char* raw = arguments[position];
        if (raw == nullptr) {
            parsed.failed_position = position;
            return Result<ParsedArguments, ErrorCode>{parsed, ErrorCode::INVALID_ARGUMENT};
        }
        size_t length = 0;
        while (length <= MAX_ARGUMENT_LENGTH && raw[length] != '\0') {
            ++length;
        }
        const StringView argument{raw, length};
        if (length == 0 || length > MAX_ARGUMENT_LENGTH || !isValidUtf8(argument)) {
            parsed.failed_position = position;
            return Result<ParsedArguments, ErrorCode>{parsed, ErrorCode::INVALID_ARGUMENT};
        }
        if (isOption(argument, "--list")) {
            parsed.is_listing = true;
            continue;
        }
        if (isOption(argument, "--keep-values")) {
            parsed.options.keep_values = true;
            continue;
        }
        StringView* target = nullptr;
        if (isOption(argument, "--suite")) {
            target = &parsed.options.suite_name;
        } else if (isOption(argument, "--filter")) {
            target = &parsed.options.test_filter;
        } else if (isOption(argument, "--output")) {
            target = &parsed.options.output_path;
        }
        if (target == nullptr || position + 1 >= argument_count) {
            parsed.failed_position = position;
            return Result<ParsedArguments, ErrorCode>{parsed, ErrorCode::INVALID_ARGUMENT};
        }
        const char* value = arguments[++position];
        size_t value_length = 0;
        while (value != nullptr && value_length <= MAX_ARGUMENT_LENGTH && value[value_length] != '\0') {
            ++value_length;
        }
        const StringView value_view{value, value_length};
        if (value == nullptr || value_length == 0 || value_length > MAX_ARGUMENT_LENGTH || !isValidUtf8(value_view)) {
            parsed.failed_position = position;
            return Result<ParsedArguments, ErrorCode>{parsed, ErrorCode::INVALID_ARGUMENT};
        }
        *target = value_view;
    }
    return Result<ParsedArguments, ErrorCode>{parsed, ErrorCode::SUCCESS};
}

inline const char* describeError(ErrorCode code) {
    switch (code) {
    case ErrorCode::SUCCESS:
        return "success";
    case ErrorCode::INVALID_ARGUMENT:
        return "invalid argument";
    case ErrorCode::UNKNOWN_SUITE:
        return "unknown suite";
    case ErrorCode::TOO_MANY_SUITES:
        return "more than 63 suites";
    case ErrorCode::CYCLIC_PRECONDITION:
        return "cyclic pre condition";
    case ErrorCode::FILE_OPEN_FAILED:
        return "cannot open output file";
    case ErrorCode::FILE_WRITE_FAILED:
        return "cannot write output file";
    case ErrorCode::TOO_MANY_CASES:
        return "too many cases";
    }
    return "unknown error";
}

inline void writeError(std::FILE* stream, const Runner& runner, ErrorCode code) {
    if (code == ErrorCode::TOO_MANY_CASES && runner.too_many_cases_group != nullptr) {
        std::fprintf(stream, "kiotty-test: %s makes %llu cases, more than max_case_count %u\n", runner.too_many_cases_group->id,
                     static_cast<unsigned long long>(runner.too_many_cases_count), runner.max_case_count);
        return;
    }
    std::fprintf(stream, "kiotty-test: %s\n", describeError(code));
}

inline void closeOutputFile(Runner& runner) {
    closeFile(runner.output_file);
    runner.output_file = nullptr;
}

inline Result<RunSummary, ErrorCode> runSelectedTests(Runner& runner, const RunOptions& options) {
    ErrorCode code = prepareTests(runner, options);
    if (code == ErrorCode::SUCCESS) {
        code = orderTests(runner);
    }
    if (code == ErrorCode::SUCCESS && options.output_path.pointer != nullptr) {
        code = createDirectories(options.output_path);
    }
    if (code == ErrorCode::SUCCESS && options.output_path.pointer != nullptr) {
        const Result<std::FILE*, ErrorCode> opened = openFile(options.output_path, FileMode::WRITE);
        code = opened.code;
        runner.output_file = opened.value;
        if (code == ErrorCode::SUCCESS) {
            runner.record_buffer.assign(measureRecordCapacity(runner), 0);
            writeDefinitions(runner);
        }
    }
    if (code != ErrorCode::SUCCESS) {
        return Result<RunSummary, ErrorCode>{RunSummary{}, code};
    }
    for (const uint32_t test_index : runner.run_order) {
        runOne(runner, test_index);
    }
    releaseEnvironments(runner);
    const RunSummary summary = summarizeTests(runner);
    writeEndRun(runner, summary);
    closeOutputFile(runner);
    return Result<RunSummary, ErrorCode>{summary, ErrorCode::SUCCESS};
}

inline int runProgram(int argument_count, char** arguments, std::FILE* output, std::FILE* error) {
    const Result<ParsedArguments, ErrorCode> parsed = parseArguments(argument_count, arguments);
    if (!parsed) {
        std::fprintf(error, "kiotty-test: invalid argument at position %d\n", parsed.value.failed_position);
        return static_cast<int>(ExitCode::NOT_RUN);
    }
    Runner& runner = accessRunner();
    if (parsed.value.is_listing) {
        const ErrorCode code = prepareTests(runner, parsed.value.options);
        if (code != ErrorCode::SUCCESS) {
            writeError(error, runner, code);
            return static_cast<int>(ExitCode::NOT_RUN);
        }
        writeTestList(output, runner);
        return static_cast<int>(ExitCode::ALL_PASSED);
    }
    const Result<RunSummary, ErrorCode> ran = runSelectedTests(runner, parsed.value.options);
    if (!ran) {
        writeError(error, runner, ran.code);
        return static_cast<int>(ExitCode::NOT_RUN);
    }
    writeReport(output, runner, ran.value);
    return static_cast<int>(ran.value.failed_count == 0 ? ExitCode::ALL_PASSED : ExitCode::SOME_FAILED);
}

}

inline int run(int argument_count, char** arguments) {
    return implementation::runProgram(argument_count, arguments, stdout, stderr);
}

inline Result<RunSummary, ErrorCode> runTests(const RunOptions& options) {
    return implementation::runSelectedTests(implementation::accessRunner(), options);
}

inline Result<Results, ErrorCode> listTests(const RunOptions& options) {
    implementation::Runner& runner = implementation::accessRunner();
    const ErrorCode code = implementation::prepareTests(runner, options);
    return Result<Results, ErrorCode>{implementation::viewRunnerResults(runner), code};
}

inline Results viewResults() {
    return implementation::viewRunnerResults(implementation::accessRunner());
}

inline size_t formatValue(const CriteriaValue& value, char* buffer, size_t capacity) {
    size_t length = 0;
    implementation::forEachValuePiece(value, [&length, buffer, capacity](const char* piece, size_t piece_length) {
        if (piece_length > 0 && capacity > 0 && length < capacity - 1) {
            const size_t room = capacity - 1 - length;
            std::memcpy(buffer + length, piece, piece_length < room ? piece_length : room);
        }
        length += piece_length;
    });
    if (capacity > 0) {
        buffer[length < capacity - 1 ? length : capacity - 1] = char{0};
    }
    return length;
}

}

#if defined(KT_ENABLE_JNI)
namespace kt {
namespace implementation {

inline void throwJava(JNIEnv* environment, const char* class_name, const char* message) {
    jclass type = environment->FindClass(class_name);
    if (type != nullptr) {
        environment->ThrowNew(type, message);
        environment->DeleteLocalRef(type);
    }
}

// A failure message holds the definition texts of one test and at most four values of that test. String values are
// in the value buffer, so it bounds them; the margin covers numbers, enum names and fixed words.
inline size_t measureMessageCapacity(const Runner& runner) {
    constexpr size_t MESSAGE_PARTS = 4;
    constexpr size_t MESSAGE_MARGIN = 4096;
    return measureRecordCapacity(runner) * MESSAGE_PARTS + runner.value_buffer.size() + CRITERIA_VALUE_COUNT * MAX_NUMBER_TEXT_LENGTH +
           MESSAGE_MARGIN;
}

inline void putTab(TextOutput& output) {
    putText(output, "\t");
}

inline void trimLastNewline(TextOutput& output) {
    if (output.length > 0 && output.buffer[output.length - 1] == '\n') {
        output.buffer[--output.length] = '\0';
    }
}

}
}

extern "C" JNIEXPORT jobjectArray JNICALL Java_dev_kiotty_test_KiottyNative_list(JNIEnv* environment, jclass, jstring suite_name) {
    namespace ki = ::kt::implementation;
    ki::Runner& runner = ki::accessRunner();
    ki::releaseEnvironments(runner);
    ::kt::RunOptions options{};
    runner.suite_name_buffer.clear();
    if (suite_name != nullptr) {
        const char* text = environment->GetStringUTFChars(suite_name, nullptr);
        if (text == nullptr) {
            return nullptr;
        }
        runner.suite_name_buffer.assign(text, text + std::strlen(text));
        environment->ReleaseStringUTFChars(suite_name, text);
    }
    if (!runner.suite_name_buffer.empty()) {
        options.suite_name = ::kt::StringView{runner.suite_name_buffer.data(), runner.suite_name_buffer.size()};
    }
    ::kt::ErrorCode code = ki::prepareTests(runner, options);
    if (code == ::kt::ErrorCode::SUCCESS) {
        code = ki::orderTests(runner);
    }
    if (code != ::kt::ErrorCode::SUCCESS) {
        runner.run_order.clear();
        ki::throwJava(environment, "java/lang/IllegalStateException", ki::describeError(code));
        return nullptr;
    }
    runner.message_buffer.assign(ki::measureMessageCapacity(runner), '\0');
    jclass string_type = environment->FindClass("java/lang/String");
    if (string_type == nullptr) {
        return nullptr;
    }
    jobjectArray entries = environment->NewObjectArray(static_cast<jsize>(runner.run_order.size()), string_type, nullptr);
    environment->DeleteLocalRef(string_type);
    if (entries == nullptr) {
        return nullptr;
    }
    for (size_t position = 0; position < runner.run_order.size(); ++position) {
        const ::kt::TestResult& test = runner.tests[runner.run_order[position]];
        ki::TextOutput output = ki::toBuffer(runner.message_buffer);
        ki::putText(output, test.kind == ::kt::TestKind::POST_CONDITION ? "POST" : "TEST");
        ki::putTab(output);
        ki::putView(output, test.id);
        ki::putTab(output);
        ki::putView(output, test.summary);
        ki::putTab(output);
        ki::putView(output, test.location.file);
        ki::putTab(output);
        ki::putUnsigned(output, test.location.line);
        jstring entry = environment->NewStringUTF(output.buffer);
        if (entry == nullptr) {
            return nullptr;
        }
        environment->SetObjectArrayElement(entries, static_cast<jsize>(position), entry);
        environment->DeleteLocalRef(entry);
    }
    return entries;
}

extern "C" JNIEXPORT jstring JNICALL Java_dev_kiotty_test_KiottyNative_run(JNIEnv* environment, jclass, jint position) {
    namespace ki = ::kt::implementation;
    ki::Runner& runner = ki::accessRunner();
    if (position < 0 || static_cast<size_t>(position) >= runner.run_order.size()) {
        ki::throwJava(environment, "java/lang/IndexOutOfBoundsException", "position is outside the list");
        return nullptr;
    }
    const uint32_t test_index = runner.run_order[static_cast<size_t>(position)];
    ki::runOne(runner, test_index);
    if (runner.tests[test_index].status == ::kt::TestStatus::SUCCESS) {
        return nullptr;
    }
    ki::TextOutput output = ki::toBuffer(runner.message_buffer);
    ki::putFailureBlock(output, runner, test_index);
    ki::trimLastNewline(output);
    const ::kt::SourceLocation location = ki::locateFailure(runner, test_index);
    ki::putTab(output);
    ki::putView(output, location.file);
    ki::putTab(output);
    ki::putUnsigned(output, location.line);
    return environment->NewStringUTF(output.buffer);
}

extern "C" JNIEXPORT void JNICALL Java_dev_kiotty_test_KiottyNative_finish(JNIEnv*, jclass) {
    ::kt::implementation::releaseEnvironments(::kt::implementation::accessRunner());
}
#endif

#define KT_JOIN_TOKENS(left, right) left##right
#define KT_JOIN(left, right) KT_JOIN_TOKENS(left, right)
#define KT_EXPAND(tokens) tokens
#define KT_PICK(_1, _2, _3, _4, _5, _6, _7, _8, NAME, ...) NAME
#define KT_PICK16(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, NAME, ...) NAME
#define KT_STRING_TOKENS(tokens) #tokens
#define KT_STRING(tokens) KT_STRING_TOKENS(tokens)

#define KT_TEST_DECLARE(ID, ...)                                                       \
    extern const ::kt::implementation::Definition kt_definition_##ID;                  \
    [[maybe_unused]] ::kt::implementation::Environment<                                \
        ::kt::implementation::EnvironmentOf<void(__VA_ARGS__)>::Type,                  \
        &kt_definition_##ID>                                                           \
    kt_environment_##ID()

#define KT_BODY_TYPE(NAME, DEFINITION, ENVIRONMENT)                                    \
    struct NAME {                                                                      \
        using kt_Environment = ENVIRONMENT;                                            \
        static constexpr const ::kt::implementation::Definition* kt_self = &DEFINITION; \
        static constexpr uint32_t kt_max_depth = ::kt::MAX_NUMBER_DEPTH;               \
        static void run(::kt::implementation::RunContext& kt_context);                 \
    }

#define KT_BODY_RUN(NAME, DEFINITION)                                                  \
    KT_SECTION static ::kt::implementation::DefinitionSlot KT_JOIN(NAME, _slot) = &DEFINITION; \
    [[maybe_unused]] static const bool KT_JOIN(NAME, _kept) = ::kt::implementation::isSlotKept(KT_JOIN(NAME, _slot)); \
    void NAME::run([[maybe_unused]] ::kt::implementation::RunContext& kt_context)

#define KT_TEST(ID, SUMMARY, ...)                                                      \
    KT_TEST_DECLARE(ID, __VA_ARGS__);                                                  \
    KT_BODY_TYPE(kt_body_##ID, kt_definition_##ID,                                     \
                 ::kt::implementation::EnvironmentOf<void(__VA_ARGS__)>::Type);        \
    const ::kt::implementation::Definition kt_definition_##ID =                        \
        ::kt::implementation::nameTest(                                                \
            ::kt::implementation::defineAt(::kt::implementation::DefinitionKind::TEST, nullptr, __FILE__, __LINE__), \
            #ID, SUMMARY, nullptr, &kt_body_##ID::run,                                 \
            !::std::is_void<::kt::implementation::EnvironmentOf<void(__VA_ARGS__)>::Type>::value); \
    KT_BODY_RUN(kt_body_##ID, kt_definition_##ID)

#define KT_POST_CONDITION(ID, SUMMARY)                                                 \
    extern const ::kt::implementation::Definition kt_post_definition_##ID;             \
    KT_BODY_TYPE(kt_post_##ID, kt_post_definition_##ID, void);                         \
    const ::kt::implementation::Definition kt_post_definition_##ID =                   \
        ::kt::implementation::nameTest(                                                \
            ::kt::implementation::defineAt(::kt::implementation::DefinitionKind::POST_CONDITION, nullptr, __FILE__, __LINE__), \
            #ID, SUMMARY, &kt_definition_##ID, &kt_post_##ID::run, false);             \
    KT_BODY_RUN(kt_post_##ID, kt_post_definition_##ID)

#define KT_SUITE(NAME, ...)                                                            \
    static constexpr const char* const kt_suite_patterns_##NAME[] = {__VA_ARGS__};     \
    static constexpr ::kt::implementation::Definition kt_suite_definition_##NAME =     \
        ::kt::implementation::nameSuite(                                               \
            ::kt::implementation::defineAt(::kt::implementation::DefinitionKind::SUITE, nullptr, __FILE__, __LINE__), \
            #NAME, kt_suite_patterns_##NAME);                                          \
    KT_SECTION static ::kt::implementation::DefinitionSlot kt_suite_slot_##NAME = &kt_suite_definition_##NAME; \
    [[maybe_unused]] static const bool kt_suite_kept_##NAME = ::kt::implementation::isSlotKept(kt_suite_slot_##NAME)

// Each node is declared in the init statement of an if that never takes its first branch, so a macro expands to
// one statement and the user's block becomes the final else.
#if defined(__clang__) || defined(_MSC_VER)
#define KT_SLOT(COUNTER) \
    ::kt::implementation::DefinitionSlot& KT_JOIN(kt_slot_, COUNTER) = \
        ::kt::implementation::SlotOf<&KT_JOIN(kt_node_, COUNTER)>::keep()
#else
#define KT_SLOT(COUNTER) \
    KT_SECTION static ::kt::implementation::DefinitionSlot KT_JOIN(kt_slot_, COUNTER) = &KT_JOIN(kt_node_, COUNTER)
#endif

// clang skips code generation for an if branch whose condition is a constant false, leaving static nodes in that
// branch zero filled. A branch that contains a label must be generated because a goto may enter it, so every node
// gets a label that an unreachable goto refers to.
#define KT_NODE(COUNTER, KIND, BUILDER, ...)                                                     \
    KT_JOIN(kt_label_, COUNTER):                                                                 \
    if (static constexpr ::kt::implementation::Definition KT_JOIN(kt_node_, COUNTER) =           \
            ::kt::implementation::BUILDER(                                                       \
                ::kt::implementation::defineAt(KIND, kt_self, __FILE__, __LINE__), __VA_ARGS__); \
        false) {                                                                                 \
    } else if (KT_SLOT(COUNTER); false) {                                                        \
        static_assert(KT_JOIN(kt_node_, COUNTER).depth <= kt_max_depth,                          \
                      "a number inside a scenario has at most 3 levels");                        \
        goto KT_JOIN(kt_label_, COUNTER);                                                        \
    } else

#define KT_STEP(...) KT_STEP_AT(__COUNTER__, __VA_ARGS__)
#define KT_STEP_AT(COUNTER, ...)                                                       \
    KT_NODE(COUNTER, ::kt::implementation::DefinitionKind::STEP, numberDefinition,     \
            ::kt::CriteriaType::IS_TRUE, __VA_ARGS__)                                  \
    if (::kt::implementation::StepScope KT_JOIN(kt_scope_, COUNTER){kt_context, *KT_JOIN(kt_slot_, COUNTER)}) { \
    } else

#define KT_PRE_CONDITION(ID) decltype(kt_environment_##ID())::acquire()

#define KT_CHECK_PRECONDITION(...) KT_CHECK_PRECONDITION_AT(__COUNTER__, __VA_ARGS__)
#define KT_CHECK_PRECONDITION_AT(COUNTER, ...)                                         \
    KT_NODE(COUNTER, ::kt::implementation::DefinitionKind::PRE_CONDITION, numberPreCondition, __VA_ARGS__) \
    if (::kt::implementation::reportPreCondition(kt_context, *KT_JOIN(kt_slot_, COUNTER), \
                                                 ::kt::implementation::isSatisfied(__VA_ARGS__))) { \
    } else                                                                             \
        return

#define KT_SUCCESS(...)                                                                \
    do {                                                                               \
        ::kt::implementation::Success<kt_Environment, kt_self>{}(__VA_ARGS__);         \
        return;                                                                        \
    } while (false)

#define KT_CHECK_AT(COUNTER, TYPE, CHECK, VALUES, ...)                                 \
    KT_NODE(COUNTER, ::kt::implementation::DefinitionKind::CRITERIA, numberDefinition, TYPE, __VA_ARGS__) \
    if (::kt::implementation::CHECK(kt_context, *KT_JOIN(kt_slot_, COUNTER), VALUES)) { \
    } else                                                                             \
        return

#define KT_PARENTHESIZE(...) __VA_ARGS__

#define KT_ONE_VALUE_1(T, C, a, d, v) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v), a, d)
#define KT_ONE_VALUE_2(T, C, a, b, d, v) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v), a, b, d)
#define KT_ONE_VALUE_3(T, C, a, b, c, d, v) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v), a, b, c, d)
#define KT_ONE_VALUE_4(T, C, a, b, c, e, d, v) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v), a, b, c, e, d)
#define KT_TWO_VALUES_1(T, C, a, d, v, w) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w), a, d)
#define KT_TWO_VALUES_2(T, C, a, b, d, v, w) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w), a, b, d)
#define KT_TWO_VALUES_3(T, C, a, b, c, d, v, w) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w), a, b, c, d)
#define KT_TWO_VALUES_4(T, C, a, b, c, e, d, v, w) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w), a, b, c, e, d)
#define KT_THREE_VALUES_1(T, C, a, d, v, w, x) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w, x), a, d)
#define KT_THREE_VALUES_2(T, C, a, b, d, v, w, x) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w, x), a, b, d)
#define KT_THREE_VALUES_3(T, C, a, b, c, d, v, w, x) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w, x), a, b, c, d)
#define KT_THREE_VALUES_4(T, C, a, b, c, e, d, v, w, x) KT_CHECK_AT(__COUNTER__, T, C, KT_PARENTHESIZE(v, w, x), a, b, c, e, d)

#define KT_ONE_VALUE(T, C, ...)                                                        \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_TOO_MANY, KT_TOO_MANY, KT_ONE_VALUE_4, KT_ONE_VALUE_3, \
                      KT_ONE_VALUE_2, KT_ONE_VALUE_1, KT_TOO_FEW, KT_TOO_FEW)(T, C, __VA_ARGS__))
#define KT_TWO_VALUES(T, C, ...)                                                       \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_TOO_MANY, KT_TWO_VALUES_4, KT_TWO_VALUES_3, KT_TWO_VALUES_2, \
                      KT_TWO_VALUES_1, KT_TOO_FEW, KT_TOO_FEW, KT_TOO_FEW)(T, C, __VA_ARGS__))
#define KT_THREE_VALUES(T, C, ...)                                                     \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_THREE_VALUES_4, KT_THREE_VALUES_3, KT_THREE_VALUES_2, \
                      KT_THREE_VALUES_1, KT_TOO_FEW, KT_TOO_FEW, KT_TOO_FEW, KT_TOO_FEW)(T, C, __VA_ARGS__))

#define KT_CRITERIA_TRUE(...) KT_ONE_VALUE(::kt::CriteriaType::IS_TRUE, checkTrue, __VA_ARGS__)
#define KT_CRITERIA_FALSE(...) KT_ONE_VALUE(::kt::CriteriaType::IS_FALSE, checkFalse, __VA_ARGS__)
#define KT_CRITERIA_EQUAL(...) KT_TWO_VALUES(::kt::CriteriaType::IS_EQUAL, checkEqual, __VA_ARGS__)
#define KT_CRITERIA_NOT_EQUAL(...) KT_TWO_VALUES(::kt::CriteriaType::IS_NOT_EQUAL, checkNotEqual, __VA_ARGS__)
#define KT_CRITERIA_LARGER_THAN(...) KT_TWO_VALUES(::kt::CriteriaType::IS_LARGER_THAN, checkLargerThan, __VA_ARGS__)
#define KT_CRITERIA_SMALLER_THAN(...) KT_TWO_VALUES(::kt::CriteriaType::IS_SMALLER_THAN, checkSmallerThan, __VA_ARGS__)
#define KT_CRITERIA_NO_LESS_THAN(...) KT_TWO_VALUES(::kt::CriteriaType::IS_NO_LESS_THAN, checkNoLessThan, __VA_ARGS__)
#define KT_CRITERIA_NO_MORE_THAN(...) KT_TWO_VALUES(::kt::CriteriaType::IS_NO_MORE_THAN, checkNoMoreThan, __VA_ARGS__)
#define KT_CRITERIA_IN_OPEN_RANGE(...) KT_THREE_VALUES(::kt::CriteriaType::IN_OPEN_RANGE, checkInOpenRange, __VA_ARGS__)
#define KT_CRITERIA_IN_CLOSED_RANGE(...) KT_THREE_VALUES(::kt::CriteriaType::IN_CLOSED_RANGE, checkInClosedRange, __VA_ARGS__)
#define KT_CRITERIA_IN_HALF_OPEN_RANGE(...) KT_THREE_VALUES(::kt::CriteriaType::IN_HALF_OPEN_RANGE, checkInHalfOpenRange, __VA_ARGS__)
#define KT_CRITERIA_IN_HALF_CLOSED_RANGE(...) KT_THREE_VALUES(::kt::CriteriaType::IN_HALF_CLOSED_RANGE, checkInHalfClosedRange, __VA_ARGS__)
#define KT_CRITERIA_NEAR(...) KT_THREE_VALUES(::kt::CriteriaType::IS_NEAR, checkNear, __VA_ARGS__)
#define KT_CRITERIA_STRICTLY_NEAR(...) KT_THREE_VALUES(::kt::CriteriaType::IS_STRICTLY_NEAR, checkStrictlyNear, __VA_ARGS__)

// Scenario: steps shared by several tests. The body is a normal function, not a template, so its nodes are collected
// like test nodes; the runner repeats its items under each KT_RUN_SCENARIO.
#define KT_SCENARIO(...) KT_EXPAND(KT_PICK16(__VA_ARGS__, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITH, KT_SCENARIO_WITHOUT, KT_TOO_FEW)(__VA_ARGS__))
#define KT_SCENARIO_WITHOUT(NAME) KT_SCENARIO_DEFINE(NAME, ())
#define KT_SCENARIO_WITH(NAME, ...) KT_SCENARIO_DEFINE(NAME, (__VA_ARGS__))
#define KT_SCENARIO_DEFINE(NAME, PARAMETERS)                                                    \
    extern const ::kt::implementation::Definition kt_scenario_##NAME;                           \
    struct kt_scenario_body_##NAME {                                                            \
        static constexpr const ::kt::implementation::Definition* kt_self = &kt_scenario_##NAME; \
        static constexpr uint32_t kt_max_depth = ::kt::MAX_NUMBER_DEPTH - 1;                    \
        static ::kt::implementation::ScenarioContext& kt_context;                               \
        static void run PARAMETERS;                                                             \
    };                                                                                          \
    ::kt::implementation::ScenarioContext& kt_scenario_body_##NAME::kt_context =                \
        ::kt::implementation::accessScenarioContext();                                          \
    const ::kt::implementation::Definition kt_scenario_##NAME = ::kt::implementation::nameScenario( \
        ::kt::implementation::defineAt(::kt::implementation::DefinitionKind::SCENARIO, nullptr, __FILE__, __LINE__), #NAME); \
    KT_SECTION static ::kt::implementation::DefinitionSlot kt_scenario_slot_##NAME = &kt_scenario_##NAME; \
    [[maybe_unused]] static const bool kt_scenario_kept_##NAME = ::kt::implementation::isSlotKept(kt_scenario_slot_##NAME); \
    void kt_scenario_body_##NAME::run PARAMETERS

// The call ends the calling body when the scenario failed, like a failed criteria.
#define KT_RUN_SCENARIO(...) KT_EXPAND(KT_PICK16(__VA_ARGS__, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITH, KT_RUN_SCENARIO_WITHOUT, KT_TOO_FEW, KT_TOO_FEW)(__COUNTER__, __VA_ARGS__))
#define KT_RUN_SCENARIO_WITHOUT(COUNTER, NUMBER, NAME) KT_RUN_SCENARIO_AT(COUNTER, NUMBER, NAME, ())
#define KT_RUN_SCENARIO_WITH(COUNTER, NUMBER, NAME, ...) KT_RUN_SCENARIO_AT(COUNTER, NUMBER, NAME, (__VA_ARGS__))
#define KT_RUN_SCENARIO_AT(COUNTER, NUMBER, NAME, ARGUMENTS)                                    \
    KT_NODE(COUNTER, ::kt::implementation::DefinitionKind::SCENARIO_CALL, nameScenarioCall, &kt_scenario_##NAME, NUMBER) \
    if (::kt::implementation::ScenarioCall KT_JOIN(kt_call_, COUNTER){kt_context, *KT_JOIN(kt_slot_, COUNTER)}; \
        (kt_scenario_body_##NAME::run ARGUMENTS, KT_JOIN(kt_call_, COUNTER).isFailed())) {     \
        return;                                                                                 \
    } else                                                                                      \
        static_cast<void>(0)

// Case group: one test per combination of table rows. An axis is (parameter declaration, constexpr table).
#define KT_AXIS_FIRST(DECLARATION, TABLE) DECLARATION
#define KT_AXIS_SECOND(DECLARATION, TABLE) TABLE
#define KT_AXIS_DECLARATION(AXIS) KT_EXPAND(KT_AXIS_FIRST AXIS)
#define KT_AXIS_TABLE(AXIS) KT_EXPAND(KT_AXIS_SECOND AXIS)
#define KT_CASE_AXIS(ID, INDEX, AXIS)                                                            \
    static_assert(::kt::implementation::areCaseNamesValid(KT_AXIS_TABLE(AXIS)),                  \
                  "KT_TEST_CASES: a row name is letters, digits or _ and is not empty");          \
    static_assert(::kt::implementation::areCaseNamesUnique(KT_AXIS_TABLE(AXIS)),                 \
                  "KT_TEST_CASES: row names in one table must differ");                          \
    static const char* kt_cases_name_##ID##_##INDEX(uint32_t row) {                              \
        return KT_AXIS_TABLE(AXIS)[row].name;                                                    \
    }
#define KT_CASE_AXIS_ENTRY(ID, INDEX, AXIS)                                                      \
    {KT_STRING(KT_AXIS_TABLE(AXIS)), ::kt::implementation::countCaseRows(KT_AXIS_TABLE(AXIS)), &kt_cases_name_##ID##_##INDEX}
#define KT_CASES_HEAD(ID)                                                                        \
    extern const ::kt::implementation::Definition kt_case_group_##ID;                            \
    [[maybe_unused]] static constexpr int kt_environment_##ID = 0
#define KT_CASES_TAIL(ID, SUMMARY, COUNT, ENTRIES, VALID, DECLARATIONS, ROWS)                    \
    static constexpr ::kt::implementation::CaseAxes kt_cases_axes_##ID{COUNT, {KT_PARENTHESIZE ENTRIES}, VALID}; \
    struct kt_body_##ID {                                                                        \
        static constexpr const ::kt::implementation::Definition* kt_self = &kt_case_group_##ID;  \
        static constexpr uint32_t kt_max_depth = ::kt::MAX_NUMBER_DEPTH;                         \
        static void run(::kt::implementation::RunContext& kt_context);                           \
        static void body(::kt::implementation::RunContext& kt_context, KT_PARENTHESIZE DECLARATIONS); \
    };                                                                                           \
    const ::kt::implementation::Definition kt_case_group_##ID = ::kt::implementation::nameCaseGroup( \
        ::kt::implementation::defineAt(::kt::implementation::DefinitionKind::CASE_GROUP, nullptr, __FILE__, __LINE__), \
        #ID, SUMMARY, &kt_body_##ID::run, &kt_cases_axes_##ID);                                  \
    KT_SECTION static ::kt::implementation::DefinitionSlot kt_case_group_slot_##ID = &kt_case_group_##ID; \
    [[maybe_unused]] static const bool kt_case_group_kept_##ID = ::kt::implementation::isSlotKept(kt_case_group_slot_##ID); \
    void kt_body_##ID::run(::kt::implementation::RunContext& kt_context) {                        \
        body(kt_context, KT_PARENTHESIZE ROWS);                                                  \
    }                                                                                            \
    void kt_body_##ID::body([[maybe_unused]] ::kt::implementation::RunContext& kt_context, KT_PARENTHESIZE DECLARATIONS)
#define KT_CASES_1(ID, SUMMARY, VALID, A1) \
    KT_CASES_HEAD(ID); \
    KT_CASE_AXIS(ID, 0, A1) \
    KT_CASES_TAIL(ID, SUMMARY, 1, (KT_CASE_AXIS_ENTRY(ID, 0, A1)), VALID, ([[maybe_unused]] KT_AXIS_DECLARATION(A1)), (KT_AXIS_TABLE(A1)[kt_context.case_rows[0]]))
#define KT_CASES_2(ID, SUMMARY, VALID, A1, A2) \
    KT_CASES_HEAD(ID); \
    KT_CASE_AXIS(ID, 0, A1) \
    KT_CASE_AXIS(ID, 1, A2) \
    KT_CASES_TAIL(ID, SUMMARY, 2, (KT_CASE_AXIS_ENTRY(ID, 0, A1), KT_CASE_AXIS_ENTRY(ID, 1, A2)), VALID, ([[maybe_unused]] KT_AXIS_DECLARATION(A1), [[maybe_unused]] KT_AXIS_DECLARATION(A2)), (KT_AXIS_TABLE(A1)[kt_context.case_rows[0]], KT_AXIS_TABLE(A2)[kt_context.case_rows[1]]))
#define KT_CASES_3(ID, SUMMARY, VALID, A1, A2, A3) \
    KT_CASES_HEAD(ID); \
    KT_CASE_AXIS(ID, 0, A1) \
    KT_CASE_AXIS(ID, 1, A2) \
    KT_CASE_AXIS(ID, 2, A3) \
    KT_CASES_TAIL(ID, SUMMARY, 3, (KT_CASE_AXIS_ENTRY(ID, 0, A1), KT_CASE_AXIS_ENTRY(ID, 1, A2), KT_CASE_AXIS_ENTRY(ID, 2, A3)), VALID, ([[maybe_unused]] KT_AXIS_DECLARATION(A1), [[maybe_unused]] KT_AXIS_DECLARATION(A2), [[maybe_unused]] KT_AXIS_DECLARATION(A3)), (KT_AXIS_TABLE(A1)[kt_context.case_rows[0]], KT_AXIS_TABLE(A2)[kt_context.case_rows[1]], KT_AXIS_TABLE(A3)[kt_context.case_rows[2]]))
#define KT_CASES_4(ID, SUMMARY, VALID, A1, A2, A3, A4) \
    KT_CASES_HEAD(ID); \
    KT_CASE_AXIS(ID, 0, A1) \
    KT_CASE_AXIS(ID, 1, A2) \
    KT_CASE_AXIS(ID, 2, A3) \
    KT_CASE_AXIS(ID, 3, A4) \
    KT_CASES_TAIL(ID, SUMMARY, 4, (KT_CASE_AXIS_ENTRY(ID, 0, A1), KT_CASE_AXIS_ENTRY(ID, 1, A2), KT_CASE_AXIS_ENTRY(ID, 2, A3), KT_CASE_AXIS_ENTRY(ID, 3, A4)), VALID, ([[maybe_unused]] KT_AXIS_DECLARATION(A1), [[maybe_unused]] KT_AXIS_DECLARATION(A2), [[maybe_unused]] KT_AXIS_DECLARATION(A3), [[maybe_unused]] KT_AXIS_DECLARATION(A4)), (KT_AXIS_TABLE(A1)[kt_context.case_rows[0]], KT_AXIS_TABLE(A2)[kt_context.case_rows[1]], KT_AXIS_TABLE(A3)[kt_context.case_rows[2]], KT_AXIS_TABLE(A4)[kt_context.case_rows[3]]))
#define KT_CASES_VALID_1(ID, VALID, A1) \
    static bool kt_cases_valid_##ID(const uint16_t* rows) { return VALID(KT_AXIS_TABLE(A1)[rows[0]]); }
#define KT_CASES_VALID_2(ID, VALID, A1, A2) \
    static bool kt_cases_valid_##ID(const uint16_t* rows) { return VALID(KT_AXIS_TABLE(A1)[rows[0]], KT_AXIS_TABLE(A2)[rows[1]]); }
#define KT_CASES_VALID_3(ID, VALID, A1, A2, A3) \
    static bool kt_cases_valid_##ID(const uint16_t* rows) { return VALID(KT_AXIS_TABLE(A1)[rows[0]], KT_AXIS_TABLE(A2)[rows[1]], KT_AXIS_TABLE(A3)[rows[2]]); }
#define KT_CASES_VALID_4(ID, VALID, A1, A2, A3, A4) \
    static bool kt_cases_valid_##ID(const uint16_t* rows) { return VALID(KT_AXIS_TABLE(A1)[rows[0]], KT_AXIS_TABLE(A2)[rows[1]], KT_AXIS_TABLE(A3)[rows[2]], KT_AXIS_TABLE(A4)[rows[3]]); }

#define KT_TOO_MANY_AXES(...)                                                                    \
    static_assert(sizeof(#__VA_ARGS__) == 0, "KT_TEST_CASES takes 1 to 4 axes");                \
    [[maybe_unused]] static void kt_too_many_axes()
#define KT_TEST_CASES(ID, SUMMARY, ...)                                                          \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_CASES_4, KT_CASES_3, KT_CASES_2, KT_CASES_1)(ID, SUMMARY, nullptr, __VA_ARGS__))
#define KT_TEST_CASES_IF(ID, SUMMARY, VALID, ...)                                                \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_CASES_VALID_4, KT_CASES_VALID_3, KT_CASES_VALID_2, \
                      KT_CASES_VALID_1)(ID, VALID, __VA_ARGS__))                                 \
    KT_EXPAND(KT_PICK(__VA_ARGS__, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_TOO_MANY_AXES, KT_CASES_4, KT_CASES_3, KT_CASES_2, KT_CASES_1)(ID, SUMMARY, &kt_cases_valid_##ID, __VA_ARGS__))
