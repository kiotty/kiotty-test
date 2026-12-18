// Reads a test file (UI-301, UI-302) from outside the test program and prints one line per record.
// It knows only the file format in kt::file, as any reader such as a viewer would.
//
//   event_dump FILE                 records as text
//   event_dump --truncate-all FILE  cuts the file at many lengths; each cut must read without error as a prefix
//   event_dump --split-all FILE     reads in two parts at many offsets; each must equal reading at once
#include "kiotty_test.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

namespace {

namespace kf = kt::file;

template <typename Value>
Value readValue(const unsigned char* data) {
    Value value{};
    std::memcpy(&value, data, sizeof(value));
    return value;
}

struct Item {
    uint32_t test_index;
    std::string number;
};

std::string formatNumber(const kt::Number& number) {
    std::string text;
    for (uint8_t index = 0; index < number.depth && index < kt::MAX_NUMBER_DEPTH; ++index) {
        text += (index == 0 ? "" : ".") + std::to_string(number.values[index]);
    }
    return text;
}

const char* nameTestStatus(uint8_t status) {
    const char* const names[]{"NOT_RUN", "RUNNING", "SUCCESS", "FAIL"};
    return status < 4 ? names[status] : "UNKNOWN";
}

const char* nameStepStatus(uint8_t status) {
    const char* const names[]{"TO_DO", "DOING", "SUCCESS", "FAIL"};
    return status < 4 ? names[status] : "UNKNOWN";
}

const char* nameCriteriaStatus(uint8_t status) {
    const char* const names[]{"PENDING", "SUCCESS", "FAIL"};
    return status < 3 ? names[status] : "UNKNOWN";
}

// Feeds a growing buffer; remembers the offset of the first record not yet read, like a reader following a live file.
class Reader {
public:
    bool feed(const unsigned char* data, size_t available) {
        if (_is_broken) {
            return false;
        }
        if (_offset == 0) {
            if (available < sizeof(kf::FileHeader)) {
                return true;
            }
            const auto header = readValue<kf::FileHeader>(data);
            if (std::memcmp(header.magic, kf::MAGIC, sizeof(header.magic)) != 0 || header.record_header_length != sizeof(kf::RecordHeader)) {
                return fail("bad file header");
            }
            _lines.push_back("HEADER version=" + std::to_string(header.format_version));
            _offset = sizeof(kf::FileHeader);
            _boundaries.push_back(_offset);
        }
        while (available - _offset >= sizeof(kf::RecordHeader)) {
            const auto header = readValue<kf::RecordHeader>(data + _offset);
            if (header.record_length < sizeof(kf::RecordHeader) || header.record_length % kf::RECORD_ALIGNMENT != 0) {
                return fail("bad record length");
            }
            if (available - _offset < header.record_length) {
                return true;
            }
            if (!readRecord(data + _offset, header)) {
                return fail("bad record body");
            }
            _offset += header.record_length;
            _boundaries.push_back(_offset);
        }
        return true;
    }

    const std::vector<size_t>& boundaries() const {
        return _boundaries;
    }

    const std::vector<std::string>& lines() const {
        return _lines;
    }

    size_t offset() const {
        return _offset;
    }

    const std::string& error() const {
        return _error;
    }

private:
    bool fail(const char* reason) {
        _is_broken = true;
        _error = reason;
        return false;
    }

    template <typename Body>
    bool readBody(const unsigned char* record, uint32_t length, Body& body) {
        if (sizeof(kf::RecordHeader) + sizeof(Body) > length) {
            return false;
        }
        body = readValue<Body>(record + sizeof(kf::RecordHeader));
        _position = sizeof(kf::RecordHeader) + sizeof(Body);
        return true;
    }

    bool readText(const unsigned char* record, uint32_t length, std::string& text) {
        if (_position + sizeof(uint32_t) > length) {
            return false;
        }
        const auto text_length = readValue<uint32_t>(record + _position);
        _position += sizeof(uint32_t);
        if (_position + text_length > length) {
            return false;
        }
        text.assign(reinterpret_cast<const char*>(record + _position), text_length);
        _position += text_length;
        return true;
    }

    std::string testName(uint32_t index) const {
        if (index >= _tests.size()) {
            return "?";
        }
        return _tests[index];
    }

    std::string testId(uint32_t index) const {
        if (index >= _test_ids.size()) {
            return "?";
        }
        return _test_ids[index];
    }

    std::string itemName(const std::vector<Item>& items, uint32_t index) const {
        if (index >= items.size()) {
            return "? ?";
        }
        return testId(items[index].test_index) + " " + items[index].number;
    }

    template <typename Value>
    static Value& at(std::vector<Value>& values, uint32_t index) {
        if (values.size() <= index) {
            values.resize(static_cast<size_t>(index) + 1);
        }
        return values[index];
    }

    bool readRecord(const unsigned char* record, const kf::RecordHeader& header) {
        const uint32_t length = header.record_length;
        switch (header.kind) {
        case kf::RecordKind::BEGIN_RUN: {
            kf::BeginRunBody body{};
            if (!readBody(record, length, body)) {
                return false;
            }
            _lines.push_back("BEGIN_RUN tests=" + std::to_string(body.test_count) + " suites=" + std::to_string(body.suite_count));
            return true;
        }
        case kf::RecordKind::DEFINE_SUITE: {
            kf::DefineSuiteBody body{};
            std::string name;
            if (!readBody(record, length, body) || !readText(record, length, name)) {
                return false;
            }
            _lines.push_back("DEFINE_SUITE " + name);
            return true;
        }
        case kf::RecordKind::DEFINE_TEST: {
            kf::DefineTestBody body{};
            std::string id;
            std::string summary;
            std::string file;
            if (!readBody(record, length, body) || !readText(record, length, id) || !readText(record, length, summary) ||
                !readText(record, length, file)) {
                return false;
            }
            const bool is_post = body.kind == kt::TestKind::POST_CONDITION;
            at(_tests, body.test_index) = (is_post ? "POST " : "TEST ") + id;
            at(_test_ids, body.test_index) = id;
            _lines.push_back(std::string(is_post ? "DEFINE_POST " : "DEFINE_TEST ") + id + " \"" + summary + "\"");
            return true;
        }
        case kf::RecordKind::DEFINE_CASE_GROUP: {
            kf::DefineCaseGroupBody body{};
            std::string id;
            std::string summary;
            std::string file;
            if (!readBody(record, length, body) || !readText(record, length, id) || !readText(record, length, summary) ||
                !readText(record, length, file) || body.axis_count > kt::MAX_CASE_AXIS_COUNT) {
                return false;
            }
            std::string axes[kt::MAX_CASE_AXIS_COUNT];
            for (uint32_t axis = 0; axis < body.axis_count; ++axis) {
                if (!readText(record, length, axes[axis])) {
                    return false;
                }
            }
            std::string line = "DEFINE_CASE_GROUP " + id + " count=" + std::to_string(body.case_count) +
                               " excluded=" + std::to_string(body.excluded_count) + " axes=";
            for (uint32_t axis = 0; axis < body.axis_count; ++axis) {
                line += (axis == 0 ? "" : ",") + axes[axis] + "(";
                for (uint32_t row = 0; row < body.axis_value_counts[axis]; ++row) {
                    std::string value;
                    if (!readText(record, length, value)) {
                        return false;
                    }
                    line += (row == 0 ? "" : " ") + value;
                }
                line += ")";
            }
            _lines.push_back(line);
            return true;
        }
        case kf::RecordKind::DEFINE_SCENARIO: {
            kf::DefineScenarioBody body{};
            std::string name;
            std::string file;
            std::string call_file;
            if (!readBody(record, length, body) || !readText(record, length, name) || !readText(record, length, file) ||
                !readText(record, length, call_file)) {
                return false;
            }
            _lines.push_back("DEFINE_SCENARIO " + testId(body.test_index) + " " + std::to_string(body.number) + " " + name);
            return true;
        }
        case kf::RecordKind::DEFINE_PRE_CONDITION: {
            kf::DefinePreConditionBody body{};
            if (!readBody(record, length, body)) {
                return false;
            }
            at(_pre_conditions, body.pre_condition_index) = Item{body.test_index, formatNumber(body.number)};
            _lines.push_back("DEFINE_PRE " + itemName(_pre_conditions, body.pre_condition_index) + " " + testId(body.target_test_index));
            return true;
        }
        case kf::RecordKind::DEFINE_STEP: {
            kf::DefineStepBody body{};
            std::string description;
            if (!readBody(record, length, body) || !readText(record, length, description)) {
                return false;
            }
            at(_steps, body.step_index) = Item{body.test_index, formatNumber(body.number)};
            _lines.push_back("DEFINE_STEP " + itemName(_steps, body.step_index) + " \"" + description + "\"");
            return true;
        }
        case kf::RecordKind::DEFINE_CRITERIA: {
            kf::DefineCriteriaBody body{};
            std::string description;
            if (!readBody(record, length, body) || !readText(record, length, description)) {
                return false;
            }
            at(_criterias, body.criteria_index) = Item{body.test_index, formatNumber(body.number)};
            _lines.push_back("DEFINE_CRITERIA " + itemName(_criterias, body.criteria_index) + " \"" + description + "\"");
            return true;
        }
        case kf::RecordKind::CHANGE_TEST_STATUS:
        case kf::RecordKind::CHANGE_PRE_CONDITION_STATUS:
        case kf::RecordKind::CHANGE_STEP_STATUS: {
            kf::ChangeStatusBody body{};
            if (!readBody(record, length, body)) {
                return false;
            }
            if (header.kind == kf::RecordKind::CHANGE_TEST_STATUS) {
                _lines.push_back(testName(body.index) + " " + nameTestStatus(body.status));
            } else if (header.kind == kf::RecordKind::CHANGE_PRE_CONDITION_STATUS) {
                _lines.push_back("PRE " + itemName(_pre_conditions, body.index) + " " + nameCriteriaStatus(body.status));
            } else {
                _lines.push_back("STEP " + itemName(_steps, body.index) + " " + nameStepStatus(body.status));
            }
            return true;
        }
        case kf::RecordKind::CHANGE_CRITERIA_STATUS: {
            kf::ChangeCriteriaStatusBody body{};
            std::string actual;
            std::string expected;
            std::string expected2;
            std::string delta;
            if (!readBody(record, length, body) || !readText(record, length, actual) || !readText(record, length, expected) ||
                !readText(record, length, expected2) || !readText(record, length, delta)) {
                return false;
            }
            _lines.push_back("CRITERIA " + itemName(_criterias, body.criteria_index) + " " +
                             nameCriteriaStatus(static_cast<uint8_t>(body.status)) + " actual=\"" + actual + "\" expected=\"" + expected +
                             "\" expected2=\"" + expected2 + "\" delta=\"" + delta + "\"");
            return true;
        }
        case kf::RecordKind::END_RUN: {
            kf::EndRunBody body{};
            if (!readBody(record, length, body)) {
                return false;
            }
            _lines.push_back("END_RUN passed=" + std::to_string(body.passed_count) + " failed=" + std::to_string(body.failed_count) +
                             " exit=" + std::to_string(static_cast<int>(body.exit_code)));
            return true;
        }
        }
        _lines.push_back("UNKNOWN_RECORD " + std::to_string(static_cast<unsigned>(header.kind)));
        return true;
    }

    std::vector<std::string> _lines;
    std::vector<std::string> _tests;
    std::vector<std::string> _test_ids;
    std::vector<Item> _pre_conditions;
    std::vector<Item> _steps;
    std::vector<Item> _criterias;
    std::vector<size_t> _boundaries;
    std::string _error;
    size_t _offset = 0;
    size_t _position = 0;
    bool _is_broken = false;
};

bool readFile(const char* path, std::vector<unsigned char>& bytes) {
    std::FILE* stream = std::fopen(path, "rb");
    if (stream == nullptr) {
        return false;
    }
    unsigned char chunk[4096];
    size_t length = 0;
    while ((length = std::fread(chunk, 1, sizeof(chunk), stream)) > 0) {
        bytes.insert(bytes.end(), chunk, chunk + length);
    }
    std::fclose(stream);
    return true;
}

bool isPrefix(const std::vector<std::string>& part, const std::vector<std::string>& whole) {
    if (part.size() > whole.size()) {
        return false;
    }
    for (size_t index = 0; index < part.size(); ++index) {
        if (part[index] != whole[index]) {
            return false;
        }
    }
    return true;
}

int dump(const std::vector<unsigned char>& bytes) {
    Reader reader;
    const bool is_read = reader.feed(bytes.data(), bytes.size());
    for (const std::string& line : reader.lines()) {
        std::printf("%s\n", line.c_str());
    }
    if (!is_read) {
        std::printf("BROKEN %s\n", reader.error().c_str());
        return 1;
    }
    std::printf("RECORDS %zu INCOMPLETE_BYTES %zu\n", reader.lines().size(), bytes.size() - reader.offset());
    return 0;
}

// Every byte of the file header and the first records, and around every later record boundary: inside the
// record header, at the body start and just before the next record. Cutting at every byte is quadratic.
constexpr size_t DELTAS[]{0, 1, 4, 7, 8, 9, 12, 16, 24};

std::set<size_t> choosePositions(const Reader& whole, size_t size) {
    std::set<size_t> positions;
    for (size_t position = 0; position <= size && position < 256; ++position) {
        positions.insert(position);
    }
    for (const size_t boundary : whole.boundaries()) {
        for (const size_t delta : DELTAS) {
            if (boundary + delta <= size) {
                positions.insert(boundary + delta);
            }
        }
        if (boundary > 0) {
            positions.insert(boundary - 1);
        }
    }
    positions.insert(size);
    return positions;
}

int truncateAll(const std::vector<unsigned char>& bytes) {
    Reader whole;
    if (!whole.feed(bytes.data(), bytes.size())) {
        std::printf("BROKEN %s\n", whole.error().c_str());
        return 1;
    }
    const std::set<size_t> positions = choosePositions(whole, bytes.size());
    for (const size_t length : positions) {
        Reader cut;
        if (!cut.feed(bytes.data(), length) || !isPrefix(cut.lines(), whole.lines())) {
            std::printf("TRUNCATE_FAILED at %zu\n", length);
            return 1;
        }
    }
    std::printf("TRUNCATE_OK cuts=%zu records=%zu\n", positions.size(), whole.lines().size());
    return 0;
}

int splitAll(const std::vector<unsigned char>& bytes) {
    Reader whole;
    if (!whole.feed(bytes.data(), bytes.size())) {
        std::printf("BROKEN %s\n", whole.error().c_str());
        return 1;
    }
    const std::set<size_t> positions = choosePositions(whole, bytes.size());
    for (const size_t split : positions) {
        Reader parts;
        if (!parts.feed(bytes.data(), split) || !parts.feed(bytes.data(), bytes.size()) || parts.lines() != whole.lines()) {
            std::printf("SPLIT_FAILED at %zu\n", split);
            return 1;
        }
    }
    std::printf("SPLIT_OK splits=%zu records=%zu\n", positions.size(), whole.lines().size());
    return 0;
}

}

int main(int argument_count, char** arguments) {
    const char* mode = argument_count == 3 ? arguments[1] : "";
    const char* path = argument_count == 3 ? arguments[2] : (argument_count == 2 ? arguments[1] : nullptr);
    std::vector<unsigned char> bytes;
    if (path == nullptr || !readFile(path, bytes)) {
        std::fprintf(stderr, "usage: event_dump [--truncate-all|--split-all] FILE\n");
        return 2;
    }
    if (std::strcmp(mode, "--truncate-all") == 0) {
        return truncateAll(bytes);
    }
    if (std::strcmp(mode, "--split-all") == 0) {
        return splitAll(bytes);
    }
    return dump(bytes);
}
