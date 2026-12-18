// UT-87: the test file of version 2 carries case groups, scenarios and their fields, in the defined record order.
#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"
#include "results_access.hpp"

namespace {

struct Size {
    const char* name;
    int bytes;
};

struct Mode {
    const char* name;
    bool is_fast;
};

constexpr Size SIZES[] = {{"SMALL", 1}, {"LARGE", 1024}};
constexpr Mode MODES[] = {{"FAST", true}, {"SAFE", false}};

constexpr bool isSupported(const Size& size, const Mode& mode) {
    return !(size.bytes > 1000 && mode.is_fast);
}

}

KT_SCENARIO(Write, int bytes) {
    KT_STEP(1, "The writer writes the bytes.") {
    }
    KT_CRITERIA_LARGER_THAN(1, "The byte count is positive.", bytes, 0);
}

KT_TEST_CASES(FILE_SIZES, "Every size is written.", (const Size& size, SIZES)) {
    KT_RUN_SCENARIO(1, Write, size.bytes);
}

KT_TEST_CASES_IF(FILE_MODES, "Every supported mode is written.", isSupported, (const Size& size, SIZES), (const Mode& mode, MODES)) {
    KT_CRITERIA_TRUE(1, "The mode has a name.", mode.name != nullptr);
    KT_RUN_SCENARIO(2, Write, size.bytes);
}

KT_TEST(FILE_TWICE_01, "One test writes twice.") {
    KT_RUN_SCENARIO(1, Write, 1);
    KT_RUN_SCENARIO(2, Write, 0);
}

namespace {

constexpr const char* OUTPUT_PATH = "case_file.ktev";

bool isRecordOrderKept(const std::vector<uint16_t>& kinds) {
    // BEGIN_RUN, SUITE*, CASE_GROUP*, TEST*, SCENARIO*, PRE*, STEP*, CRITERIA*, statuses, END_RUN
    const uint16_t order[] = {6, 12, 2, 13, 3, 4, 5};
    size_t position = 0;
    size_t index = 1;
    while (index < kinds.size() && ((kinds[index] >= 2 && kinds[index] <= 6) || kinds[index] == 12 || kinds[index] == 13)) {
        while (position < sizeof(order) / sizeof(order[0]) && order[position] != kinds[index]) {
            ++position;
        }
        if (position == sizeof(order) / sizeof(order[0])) {
            return false;
        }
        ++index;
    }
    return index > 1;
}

}

int main(int, char** arguments) {
    check::Counter counter{};
    char* run_arguments[] = {arguments[0], const_cast<char*>("--output"), const_cast<char*>(OUTPUT_PATH)};
    check::CapturedText output{};
    check::CapturedText error{};
    check::runCaptured(3, run_arguments, "case_file_output.txt", "case_file_error.txt", output, error);
    const std::vector<unsigned char> bytes = check::readFileBytes(OUTPUT_PATH);
    check::EventReader reader;
    check::expect(counter, reader.feed(bytes.data(), bytes.size()) && reader.offset() == bytes.size(), "the file reads to the end");
    const check::EventModel& model = reader.model();
    const kt::Results results = kt::viewResults();
    check::expect(counter, bytes.size() > 8 && bytes[4] == 2, "format version 2");
    check::expect(counter, isRecordOrderKept(model.kinds), "SUITE, CASE_GROUP, TEST, SCENARIO, PRE, STEP, CRITERIA order");
    check::expect(counter, model.case_groups.size() == results.case_groups.length && model.case_groups.size() == 2, "two case groups");
    for (size_t index = 0; index < model.case_groups.size() && index < results.case_groups.length; ++index) {
        const check::CaseGroupEntry& entry = model.case_groups[index];
        const kt::CaseGroupResult& group = results.case_groups.pointer[index];
        bool is_same = check::isText(group.id, entry.id.c_str()) && check::isText(group.summary, entry.summary.c_str()) &&
                       check::isText(group.location.file, entry.file.c_str()) && group.location.line == entry.line &&
                       group.first_test_index == entry.first_test_index && group.case_count == entry.case_count &&
                       group.excluded_count == entry.excluded_count && entry.axis_names.size() == group.axis_count;
        for (uint32_t axis = 0; is_same && axis < group.axis_count; ++axis) {
            is_same = check::isText(group.axis_names[axis], entry.axis_names[axis].c_str()) && entry.axis_values[axis].size() == group.axis_values[axis].length;
            for (size_t row = 0; is_same && row < group.axis_values[axis].length; ++row) {
                is_same = check::isText(group.axis_values[axis].pointer[row], entry.axis_values[axis][row].c_str());
            }
        }
        check::expect(counter, is_same, "case group fields match viewResults");
    }
    check::expect(counter, model.case_groups.size() == 2 && model.case_groups[1].excluded_count == 1 && model.case_groups[1].case_count == 3,
                  "the second group has 3 cases and 1 excluded");
    check::expect(counter, model.scenarios.size() == results.scenarios.length && model.scenarios.size() == 2 + 3 + 2, "seven scenario results");
    for (size_t index = 0; index < model.scenarios.size() && index < results.scenarios.length; ++index) {
        const check::ScenarioEntry& entry = model.scenarios[index];
        const kt::ScenarioResult& scenario = results.scenarios.pointer[index];
        check::expect(counter, check::isText(scenario.name, entry.name.c_str()) && check::isText(scenario.location.file, entry.file.c_str()) &&
                                   check::isText(scenario.call_location.file, entry.call_file.c_str()) && scenario.location.line == entry.line &&
                                   scenario.call_location.line == entry.call_line && scenario.test_index == entry.test_index &&
                                   scenario.number.values[0] == entry.number,
                      "scenario fields match viewResults");
    }
    bool are_tests_same = model.tests.size() == results.tests.length;
    for (size_t index = 0; are_tests_same && index < model.tests.size(); ++index) {
        const kt::TestResult& test = results.tests.pointer[index];
        const check::TestEntry& entry = model.tests[index];
        are_tests_same = check::isText(test.id, entry.id.c_str()) && test.case_group_index == entry.case_group_index &&
                         std::memcmp(test.axis_value_indices, entry.axis_value_indices, sizeof(entry.axis_value_indices)) == 0 &&
                         entry.status == static_cast<uint8_t>(test.status);
    }
    check::expect(counter, are_tests_same, "test ids, case fields and statuses match");
    bool are_items_same = model.steps.size() == results.steps.length && model.criterias.size() == results.criterias.length;
    for (size_t index = 0; are_items_same && index < model.steps.size(); ++index) {
        are_items_same = model.steps[index].scenario_index == results.steps.pointer[index].scenario_index &&
                         model.steps[index].status == static_cast<uint8_t>(results.steps.pointer[index].status);
    }
    for (size_t index = 0; are_items_same && index < model.criterias.size(); ++index) {
        are_items_same = model.criterias[index].scenario_index == results.criterias.pointer[index].scenario_index &&
                         model.criterias[index].status == static_cast<uint8_t>(results.criterias.pointer[index].status);
    }
    check::expect(counter, are_items_same, "item scenario indices and statuses match");
    const uint32_t twice = check::findTestIndex(results, "FILE_TWICE_01");
    check::expect(counter, twice != kt::INVALID_INDEX && results.tests.pointer[twice].status == kt::TestStatus::FAIL, "the second write fails");
    return check::finish(counter, "case_file_check");
}
