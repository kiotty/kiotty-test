#pragma once

#include "kiotty_test.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace check {

struct TestEntry {
    std::string id;
    std::string summary;
    std::string file;
    uint64_t suite_mask = 0;
    uint32_t target_test_index = kt::INVALID_INDEX;
    uint32_t line = 0;
    uint8_t kind = 0;
    uint8_t status = 0;
};

struct ItemEntry {
    std::string description;
    std::string actual;
    std::string expected;
    std::string expected2;
    std::string delta;
    kt::Number number{};
    uint32_t test_index = kt::INVALID_INDEX;
    uint32_t parent_index = kt::INVALID_INDEX;
    uint32_t target_test_index = kt::INVALID_INDEX;
    uint32_t step_index = kt::INVALID_INDEX;
    uint32_t line = 0;
    uint8_t type = 0;
    uint8_t status = 0;
};

struct StatusChange {
    uint16_t kind;
    uint32_t index;
    uint8_t status;
};

struct EventModel {
    bool has_header = false;
    bool has_end = false;
    uint32_t test_count = 0;
    uint32_t suite_count = 0;
    uint32_t passed_count = 0;
    uint32_t failed_count = 0;
    int32_t exit_code = -1;
    std::vector<std::string> suites;
    std::vector<TestEntry> tests;
    std::vector<ItemEntry> pre_conditions;
    std::vector<ItemEntry> steps;
    std::vector<ItemEntry> criterias;
    std::vector<uint16_t> kinds;
    std::vector<uint32_t> lengths;
    std::vector<StatusChange> changes;
};

template <typename Value>
Value readValue(const unsigned char* data) {
    Value value{};
    std::memcpy(&value, data, sizeof(value));
    return value;
}

template <typename Entry>
Entry& entryAt(std::vector<Entry>& entries, uint32_t index) {
    if (entries.size() <= index) {
        entries.resize(static_cast<size_t>(index) + 1);
    }
    return entries[index];
}

class EventReader {
public:
    bool feed(const unsigned char* data, size_t available) {
        if (_is_broken) {
            return false;
        }
        if (!_model.has_header) {
            if (available < sizeof(kt::file::FileHeader)) {
                return true;
            }
            const auto header = readValue<kt::file::FileHeader>(data);
            if (std::memcmp(header.magic, kt::file::MAGIC, sizeof(header.magic)) != 0 || header.format_version > kt::file::FORMAT_VERSION ||
                header.record_header_length != sizeof(kt::file::RecordHeader)) {
                _is_broken = true;
                return false;
            }
            _model.has_header = true;
            _offset = sizeof(kt::file::FileHeader);
        }
        while (available - _offset >= sizeof(kt::file::RecordHeader)) {
            const auto header = readValue<kt::file::RecordHeader>(data + _offset);
            if (header.record_length < sizeof(kt::file::RecordHeader) || header.record_length % kt::file::RECORD_ALIGNMENT != 0) {
                _is_broken = true;
                return false;
            }
            if (available - _offset < header.record_length) {
                return true;
            }
            if (!readRecord(data + _offset, header)) {
                _is_broken = true;
                return false;
            }
            _offset += header.record_length;
        }
        return true;
    }

    const EventModel& model() const {
        return _model;
    }

    size_t offset() const {
        return _offset;
    }

private:
    bool readText(const unsigned char* record, uint32_t record_length, size_t& position, std::string& text) {
        if (position + sizeof(uint32_t) > record_length) {
            return false;
        }
        const auto length = readValue<uint32_t>(record + position);
        position += sizeof(uint32_t);
        if (position + length > record_length) {
            return false;
        }
        text.assign(reinterpret_cast<const char*>(record + position), length);
        position += length;
        return true;
    }

    template <typename Body>
    bool readBody(const unsigned char* record, uint32_t record_length, Body& body) {
        if (sizeof(kt::file::RecordHeader) + sizeof(Body) > record_length) {
            return false;
        }
        body = readValue<Body>(record + sizeof(kt::file::RecordHeader));
        return true;
    }

    bool readRecord(const unsigned char* record, const kt::file::RecordHeader& header) {
        namespace kf = kt::file;
        const uint32_t length = header.record_length;
        size_t position = 0;
        bool is_valid = true;
        switch (header.kind) {
        case kf::RecordKind::BEGIN_RUN: {
            kf::BeginRunBody body{};
            is_valid = readBody(record, length, body);
            _model.test_count = body.test_count;
            _model.suite_count = body.suite_count;
            break;
        }
        case kf::RecordKind::DEFINE_SUITE: {
            kf::DefineSuiteBody body{};
            is_valid = readBody(record, length, body);
            position = sizeof(kf::RecordHeader) + sizeof(body);
            is_valid = is_valid && readText(record, length, position, entryAt(_model.suites, body.suite_index));
            break;
        }
        case kf::RecordKind::DEFINE_TEST: {
            kf::DefineTestBody body{};
            is_valid = readBody(record, length, body);
            TestEntry& test = entryAt(_model.tests, body.test_index);
            test.suite_mask = body.suite_mask;
            test.target_test_index = body.target_test_index;
            test.line = body.line;
            test.kind = static_cast<uint8_t>(body.kind);
            position = sizeof(kf::RecordHeader) + sizeof(body);
            is_valid = is_valid && readText(record, length, position, test.id) && readText(record, length, position, test.summary) &&
                       readText(record, length, position, test.file);
            break;
        }
        case kf::RecordKind::DEFINE_PRE_CONDITION: {
            kf::DefinePreConditionBody body{};
            is_valid = readBody(record, length, body);
            ItemEntry& item = entryAt(_model.pre_conditions, body.pre_condition_index);
            item.number = body.number;
            item.test_index = body.test_index;
            item.target_test_index = body.target_test_index;
            item.parent_index = body.parent_index;
            break;
        }
        case kf::RecordKind::DEFINE_STEP: {
            kf::DefineStepBody body{};
            is_valid = readBody(record, length, body);
            ItemEntry& item = entryAt(_model.steps, body.step_index);
            item.number = body.number;
            item.test_index = body.test_index;
            item.parent_index = body.parent_index;
            item.line = body.line;
            position = sizeof(kf::RecordHeader) + sizeof(body);
            is_valid = is_valid && readText(record, length, position, item.description);
            break;
        }
        case kf::RecordKind::DEFINE_CRITERIA: {
            kf::DefineCriteriaBody body{};
            is_valid = readBody(record, length, body);
            ItemEntry& item = entryAt(_model.criterias, body.criteria_index);
            item.number = body.number;
            item.test_index = body.test_index;
            item.parent_index = body.parent_index;
            item.line = body.line;
            item.type = static_cast<uint8_t>(body.type);
            position = sizeof(kf::RecordHeader) + sizeof(body);
            is_valid = is_valid && readText(record, length, position, item.description);
            break;
        }
        case kf::RecordKind::CHANGE_TEST_STATUS:
        case kf::RecordKind::CHANGE_PRE_CONDITION_STATUS:
        case kf::RecordKind::CHANGE_STEP_STATUS: {
            kf::ChangeStatusBody body{};
            is_valid = readBody(record, length, body);
            if (header.kind == kf::RecordKind::CHANGE_TEST_STATUS) {
                entryAt(_model.tests, body.index).status = body.status;
            } else if (header.kind == kf::RecordKind::CHANGE_PRE_CONDITION_STATUS) {
                entryAt(_model.pre_conditions, body.index).status = body.status;
            } else {
                entryAt(_model.steps, body.index).status = body.status;
            }
            _model.changes.push_back(StatusChange{static_cast<uint16_t>(header.kind), body.index, body.status});
            break;
        }
        case kf::RecordKind::CHANGE_CRITERIA_STATUS: {
            kf::ChangeCriteriaStatusBody body{};
            is_valid = readBody(record, length, body);
            ItemEntry& item = entryAt(_model.criterias, body.criteria_index);
            item.status = static_cast<uint8_t>(body.status);
            item.step_index = body.step_index;
            position = sizeof(kf::RecordHeader) + sizeof(body);
            is_valid = is_valid && readText(record, length, position, item.actual) && readText(record, length, position, item.expected) &&
                       readText(record, length, position, item.expected2) && readText(record, length, position, item.delta);
            _model.changes.push_back(StatusChange{static_cast<uint16_t>(header.kind), body.criteria_index, static_cast<uint8_t>(body.status)});
            break;
        }
        case kf::RecordKind::END_RUN: {
            kf::EndRunBody body{};
            is_valid = readBody(record, length, body);
            _model.has_end = true;
            _model.passed_count = body.passed_count;
            _model.failed_count = body.failed_count;
            _model.exit_code = static_cast<int32_t>(body.exit_code);
            break;
        }
        default:
            break;
        }
        _model.kinds.push_back(static_cast<uint16_t>(header.kind));
        _model.lengths.push_back(length);
        return is_valid;
    }

    EventModel _model;
    size_t _offset = 0;
    bool _is_broken = false;
};

inline std::string describeModel(const EventModel& model) {
    std::string text;
    char buffer[128];
    std::snprintf(buffer, sizeof(buffer), "header=%d end=%d tests=%u suites=%u passed=%u failed=%u exit=%d records=%zu\n",
                  model.has_header ? 1 : 0, model.has_end ? 1 : 0, model.test_count, model.suite_count, model.passed_count,
                  model.failed_count, static_cast<int>(model.exit_code), model.kinds.size());
    text += buffer;
    for (const std::string& suite : model.suites) {
        text += "suite " + suite + "\n";
    }
    for (const TestEntry& test : model.tests) {
        std::snprintf(buffer, sizeof(buffer), " mask=%llu target=%u line=%u kind=%u status=%u\n",
                      static_cast<unsigned long long>(test.suite_mask), test.target_test_index, test.line, test.kind, test.status);
        text += "test " + test.id + " " + test.summary + " " + test.file + buffer;
    }
    const auto describeItems = [&text, &buffer](const char* name, const std::vector<ItemEntry>& items) {
        for (const ItemEntry& item : items) {
            std::snprintf(buffer, sizeof(buffer), " depth=%u test=%u parent=%u target=%u step=%u line=%u type=%u status=%u ",
                          item.number.depth, item.test_index, item.parent_index, item.target_test_index, item.step_index, item.line,
                          item.type, item.status);
            text += std::string(name) + buffer + item.description + "|" + item.actual + "|" + item.expected + "|" + item.expected2 + "|" +
                    item.delta + "\n";
        }
    };
    describeItems("pre", model.pre_conditions);
    describeItems("step", model.steps);
    describeItems("criteria", model.criterias);
    for (const StatusChange& change : model.changes) {
        std::snprintf(buffer, sizeof(buffer), "change %u %u %u\n", change.kind, change.index, change.status);
        text += buffer;
    }
    return text;
}

inline std::vector<unsigned char> readFileBytes(const char* path) {
    std::vector<unsigned char> bytes;
    const auto opened = kt::implementation::openFile(kt::StringView{path, std::strlen(path)}, kt::implementation::FileMode::READ);
    if (!opened) {
        return bytes;
    }
    unsigned char chunk[4096];
    size_t length = 0;
    while ((length = std::fread(chunk, 1, sizeof(chunk), opened.value)) > 0) {
        bytes.insert(bytes.end(), chunk, chunk + length);
    }
    kt::implementation::closeFile(opened.value);
    return bytes;
}

}
