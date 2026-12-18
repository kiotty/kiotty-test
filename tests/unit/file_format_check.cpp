#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"
#include "results_access.hpp"

#include <string>
#include <string_view>

KT_TEST(UNIT_FILE_PASS, "통과하는 테스트다.")
{
    KT_STEP(1, "통과하는 과정이다.") {
        KT_CRITERIA_EQUAL(1, "1은 1이다.", 1, 1);
    }
}

KT_TEST(UNIT_FILE_FAIL, "실패하는 테스트다.")
{
    KT_STEP(1, "실패하는 과정이다.") {
        KT_CRITERIA_IN_CLOSED_RANGE(1, "5는 1과 3 사이가 아니다.", 5, 1, 3);
    }
}

namespace {

// 300 bytes that differ only in the last character.
std::string makeLongText(char last) {
    std::string text(299, 'x');
    text += last;
    return text;
}

const std::string long_actual = makeLongText('1');
const std::string long_expected = makeLongText('2');

}

KT_TEST(UNIT_FILE_LONG, "300바이트 문자열 비교로 실패한다.")
{
    KT_CRITERIA_EQUAL(1, "끝 글자가 다르다.", std::string_view{long_actual}, std::string_view{long_expected});
}

KT_TEST(UNIT_FILE_USER, "실패한 테스트를 선행 조건으로 쓴다.")
{
    auto failed = KT_PRE_CONDITION(UNIT_FILE_FAIL);
    KT_CHECK_PRECONDITION(1, failed);
}

KT_POST_CONDITION(UNIT_FILE_FAIL, "실패한 테스트를 정리한다.")
{
}

KT_SUITE(FILE_SUITE, "UNIT_FILE_*");

namespace {

constexpr const char* OUTPUT_PATH = "file_format.ktev";

void checkLayout(check::Counter& counter, const std::vector<unsigned char>& bytes, const check::EventModel& model) {
    check::expect(counter, bytes.size() >= 8 && std::memcmp(bytes.data(), "KTEV", 4) == 0, "magic KTEV");
    check::expect(counter, bytes.size() >= 8 && bytes[4] == 2 && bytes[5] == 0 && bytes[6] == 8 && bytes[7] == 0, "version 2, header length 8");
    check::expect(counter, sizeof(kt::file::DefineTestBody) == 40 && sizeof(kt::file::DefinePreConditionBody) == 40 &&
                               sizeof(kt::file::DefineStepBody) == 40 && sizeof(kt::file::DefineCriteriaBody) == 48 &&
                               sizeof(kt::file::DefineCaseGroupBody) == 32 && sizeof(kt::file::DefineScenarioBody) == 24,
                  "fixed body sizes of version 2");
    bool is_aligned = true;
    size_t total = 8;
    for (const uint32_t length : model.lengths) {
        is_aligned = is_aligned && length % 8 == 0;
        total += length;
    }
    check::expect(counter, is_aligned, "every record_length is a multiple of 8");
    check::expect(counter, total == bytes.size(), "records fill the file exactly");
    const std::vector<uint16_t>& kinds = model.kinds;
    check::expect(counter, !kinds.empty() && kinds.front() == 1 && kinds.back() == 11, "BEGIN_RUN first, END_RUN last");
    size_t index = 1;
    while (index < kinds.size() && kinds[index] >= 2 && kinds[index] <= 6) {
        ++index;
    }
    bool has_case_record = false;
    for (const uint16_t kind : kinds) {
        has_case_record = has_case_record || kind == 12 || kind == 13;
    }
    check::expect(counter, !has_case_record, "no CASE_GROUP or SCENARIO record without cases and scenarios");
    const size_t definition_end = index;
    while (index < kinds.size() && kinds[index] >= 7 && kinds[index] <= 10) {
        ++index;
    }
    check::expect(counter, definition_end > 1 && index == kinds.size() - 1, "definitions, then statuses, then END_RUN");
}

void checkModel(check::Counter& counter, const check::EventModel& model, const kt::Results& results) {
    check::expect(counter, model.has_end && model.passed_count == 1 && model.failed_count == 4 && model.exit_code == 1, "END_RUN counts");
    check::expect(counter, model.tests.size() == results.tests.length && model.steps.size() == results.steps.length &&
                               model.criterias.size() == results.criterias.length && model.pre_conditions.size() == results.pre_conditions.length,
                  "same item counts as viewResults");
    check::expect(counter, model.suites.size() == 1 && model.suites[0] == "FILE_SUITE", "suite name");
    for (size_t index = 0; index < model.tests.size() && index < results.tests.length; ++index) {
        const kt::TestResult& test = results.tests.pointer[index];
        const check::TestEntry& entry = model.tests[index];
        check::expect(counter, check::isText(test.id, entry.id.c_str()) && check::isText(test.summary, entry.summary.c_str()) &&
                                   check::isText(test.location.file, entry.file.c_str()) && entry.line == test.location.line,
                      "test strings match");
        check::expect(counter, entry.status == static_cast<uint8_t>(test.status) && entry.kind == static_cast<uint8_t>(test.kind) &&
                                   entry.suite_mask == test.suite_mask && entry.target_test_index == test.target_test_index,
                      "test status and links match");
    }
    for (size_t index = 0; index < model.steps.size() && index < results.steps.length; ++index) {
        const kt::StepResult& step = results.steps.pointer[index];
        const check::ItemEntry& entry = model.steps[index];
        check::expect(counter, check::isText(step.description, entry.description.c_str()) && entry.status == static_cast<uint8_t>(step.status) &&
                                   entry.test_index == step.test_index,
                      "step matches");
    }
    for (size_t index = 0; index < model.criterias.size() && index < results.criterias.length; ++index) {
        const kt::CriteriaResult& criteria = results.criterias.pointer[index];
        const check::ItemEntry& entry = model.criterias[index];
        check::expect(counter, check::isText(criteria.description, entry.description.c_str()) &&
                                   entry.status == static_cast<uint8_t>(criteria.status) && entry.type == static_cast<uint8_t>(criteria.type) &&
                                   entry.actual == check::formatted(criteria.actual) && entry.expected == check::formatted(criteria.expected) &&
                                   entry.expected2 == check::formatted(criteria.expected2) && entry.delta == check::formatted(criteria.delta) && entry.step_index == criteria.step_index,
                      "criteria matches");
    }
    for (size_t index = 0; index < model.pre_conditions.size() && index < results.pre_conditions.length; ++index) {
        const kt::PreConditionResult& pre_condition = results.pre_conditions.pointer[index];
        const check::ItemEntry& entry = model.pre_conditions[index];
        check::expect(counter, entry.status == static_cast<uint8_t>(pre_condition.status) &&
                                   entry.target_test_index == pre_condition.target_test_index && entry.test_index == pre_condition.test_index,
                      "pre condition matches");
    }
    const kt::TestResult* failed = check::findTest(results, "UNIT_FILE_FAIL");
    const check::ItemEntry& range = model.criterias[failed->first_criteria_index];
    check::expect(counter, range.actual == "5" && range.expected == "1" && range.expected2 == "3", "range failure values are in the file");
    const kt::TestResult* long_test = check::findTest(results, "UNIT_FILE_LONG");
    const check::ItemEntry& long_entry = model.criterias[long_test->first_criteria_index];
    check::expect(counter, long_entry.actual.size() == 302 && long_entry.actual == "\"" + long_actual + "\"" && long_entry.expected.size() == 302 &&
                               long_entry.expected == "\"" + long_expected + "\"",
                  "300 byte values are in the file in full");
    const size_t unaligned = sizeof(kt::file::RecordHeader) + sizeof(kt::file::ChangeCriteriaStatusBody) + 4 * sizeof(uint32_t) + 302 + 302;
    const size_t record_length = (unaligned + 7) / 8 * 8;
    bool has_record = false;
    for (size_t index = 0; index < model.kinds.size(); ++index) {
        has_record = has_record || (model.kinds[index] == static_cast<uint16_t>(kt::file::RecordKind::CHANGE_CRITERIA_STATUS) && model.lengths[index] == record_length);
    }
    check::expect(counter, has_record, "the long criteria record is header + body + 4 values rounded up to 8");
}

void checkTruncation(check::Counter& counter, const std::vector<unsigned char>& bytes, const check::EventModel& full) {
    std::vector<size_t> ends;
    size_t end = 8;
    for (const uint32_t length : full.lengths) {
        end += length;
        ends.push_back(end);
    }
    bool is_all_valid = true;
    for (size_t cut = 1; cut <= bytes.size(); ++cut) {
        check::EventReader reader;
        const bool is_read = reader.feed(bytes.data(), cut);
        size_t expected_count = 0;
        while (expected_count < ends.size() && ends[expected_count] <= cut) {
            ++expected_count;
        }
        if (!is_read || reader.model().kinds.size() != expected_count || reader.model().has_header != (cut >= 8)) {
            std::printf("  cut %zu: read=%d records=%zu expected=%zu\n", cut, is_read ? 1 : 0, reader.model().kinds.size(), expected_count);
            is_all_valid = false;
            break;
        }
    }
    check::expect(counter, is_all_valid, "every truncation reads up to the last complete record");
}

void checkIncremental(check::Counter& counter, const std::vector<unsigned char>& bytes, const std::string& expected) {
    const size_t size = bytes.size();
    const size_t cuts[][2] = {{size / 3, size * 2 / 3}, {13, size - 5}, {8, 9}, {1, size - 1}, {size / 2, size / 2 + 3}};
    for (const auto& cut : cuts) {
        check::EventReader reader;
        const bool is_read = reader.feed(bytes.data(), cut[0]) && reader.feed(bytes.data(), cut[1]) && reader.feed(bytes.data(), size);
        check::expect(counter, is_read && check::describeModel(reader.model()) == expected, "reading in three parts gives the same model");
    }
}

}

int main() {
    check::Counter counter{};
    kt::RunOptions options{};
    options.output_path = kt::StringView{OUTPUT_PATH, std::strlen(OUTPUT_PATH)};
    const auto ran = kt::runTests(options);
    check::expect(counter, ran.code == kt::ErrorCode::SUCCESS && ran.value.failed_count == 4, "run with output");
    const std::vector<unsigned char> bytes = check::readFileBytes(OUTPUT_PATH);
    check::EventReader reader;
    check::expect(counter, reader.feed(bytes.data(), bytes.size()) && reader.offset() == bytes.size(), "whole file reads");
    const check::EventModel& model = reader.model();
    checkLayout(counter, bytes, model);
    checkModel(counter, model, kt::viewResults());
    checkTruncation(counter, bytes, model);
    checkIncremental(counter, bytes, check::describeModel(model));
    unsigned char broken[8] = {'K', 'T', 'E', 'X', 1, 0, 8, 0};
    check::EventReader broken_reader;
    check::expect(counter, !broken_reader.feed(broken, sizeof(broken)), "wrong magic is rejected");
    unsigned char future[8] = {'K', 'T', 'E', 'V', 3, 0, 8, 0};
    check::EventReader future_reader;
    check::expect(counter, !future_reader.feed(future, sizeof(future)), "newer version is rejected");
    return check::finish(counter, "file_format_check");
}
