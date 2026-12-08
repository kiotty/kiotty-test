#include "kiotty_test.hpp"

#include "check.hpp"

#include <cstring>

namespace {

namespace ki = kt::implementation;

constexpr ki::Definition MANUAL_DEFINITION = ki::defineAt(ki::DefinitionKind::SUITE, nullptr, __FILE__, __LINE__);
KT_SECTION ki::DefinitionSlot manual_slot = &MANUAL_DEFINITION;
[[maybe_unused]] const bool manual_slot_kept = ki::isSlotKept(manual_slot);

kt::StringView viewOf(const char* text) {
    return kt::StringView{text, std::strlen(text)};
}

void checkSection(check::Counter& counter) {
    const kt::Span<ki::DefinitionSlot> slots = ki::findDefinitionSlots();
    size_t found_count = 0;
    bool has_manual = false;
    for (size_t index = 0; index < slots.length; ++index) {
        const ki::Definition* definition = ki::readDefinitionSlot(slots, index);
        if (definition == nullptr) {
            continue;
        }
        ++found_count;
        has_manual = has_manual || definition == &MANUAL_DEFINITION;
    }
    check::expect(counter, found_count == 1, "section holds exactly one slot");
    check::expect(counter, has_manual, "section slot points at the manual definition");
    check::expect(counter, ki::readDefinitionSlot(slots, slots.length) == nullptr, "reading past the section gives null");
}

void checkUtf8(check::Counter& counter) {
    const char korean[] = "\xED\x95\x9C";
    const ki::DecodedCodePoint decoded = ki::decodeUtf8(kt::StringView{korean, 3}, 0);
    check::expect(counter, decoded.code_point == 0xD55Cu && decoded.length == 3, "decodes a three byte character");
    const char emoji[] = "\xF0\x9F\x98\x80";
    check::expect(counter, ki::decodeUtf8(kt::StringView{emoji, 4}, 0).code_point == 0x1F600u, "decodes a four byte character");
    check::expect(counter, ki::isValidUtf8(viewOf("plain ascii")), "ascii is valid");
    check::expect(counter, ki::isValidUtf8(kt::StringView{"", 0}), "empty text is valid");
    check::expect(counter, !ki::isValidUtf8(kt::StringView{korean, 2}), "truncated character is invalid");
    const char overlong[] = "\xC0\xAF";
    check::expect(counter, !ki::isValidUtf8(kt::StringView{overlong, 2}), "overlong encoding is invalid");
    const char surrogate[] = "\xED\xA0\x80";
    check::expect(counter, !ki::isValidUtf8(kt::StringView{surrogate, 3}), "surrogate is invalid");
    const char too_large[] = "\xF4\x90\x80\x80";
    check::expect(counter, !ki::isValidUtf8(kt::StringView{too_large, 4}), "code point above 0x10FFFF is invalid");
    const char lone_continuation[] = "\x80";
    check::expect(counter, !ki::isValidUtf8(kt::StringView{lone_continuation, 1}), "lone continuation byte is invalid");
}

void checkRoundTrip(check::Counter& counter, const char* path, const char* description) {
    const unsigned char written[] = {'K', 'T', 'E', 'V', 0x00, 0xFF, 0x0A, 0x0D};
    const auto opened = ki::openFile(viewOf(path), ki::FileMode::WRITE);
    check::expect(counter, static_cast<bool>(opened), description);
    if (!opened) {
        return;
    }
    check::expect(counter, ki::writeFile(opened.value, written, sizeof(written)) == kt::ErrorCode::SUCCESS, description);
    ki::closeFile(opened.value);

    const auto reopened = ki::openFile(viewOf(path), ki::FileMode::READ);
    check::expect(counter, static_cast<bool>(reopened), description);
    if (!reopened) {
        return;
    }
    unsigned char read[sizeof(written) + 1] = {};
    const size_t read_length = std::fread(read, 1, sizeof(read), reopened.value);
    ki::closeFile(reopened.value);
    check::expect(counter, read_length == sizeof(written) && std::memcmp(read, written, sizeof(written)) == 0, description);
}

void checkFiles(check::Counter& counter) {
    checkRoundTrip(counter, "platform_check_ascii.bin", "ascii path round trip keeps bytes");
    checkRoundTrip(counter, "platform_check_\xED\x95\x9C\xEA\xB8\x80.bin", "korean path round trip keeps bytes");
    check::expect(counter, ki::openFile(kt::StringView{"", 0}, ki::FileMode::WRITE).code == kt::ErrorCode::FILE_OPEN_FAILED, "empty path fails");
    const char broken[] = "broken_\xC0\xAF.bin";
    check::expect(counter, ki::openFile(viewOf(broken), ki::FileMode::WRITE).code == kt::ErrorCode::FILE_OPEN_FAILED, "invalid utf-8 path fails");
    const char embedded_null[] = {'a', '\0', 'b'};
    check::expect(counter, ki::openFile(kt::StringView{embedded_null, 3}, ki::FileMode::WRITE).code == kt::ErrorCode::FILE_OPEN_FAILED, "embedded null fails");
    check::expect(counter, ki::openFile(viewOf("missing_directory/never.bin"), ki::FileMode::READ).code == kt::ErrorCode::FILE_OPEN_FAILED, "missing file fails");
    check::expect(counter, ki::writeFile(nullptr, "x", 1) == kt::ErrorCode::FILE_WRITE_FAILED, "writing to no file fails");
}

}

int main() {
    check::Counter counter{};
    checkSection(counter);
    checkUtf8(counter);
    checkFiles(counter);
    return check::finish(counter, "platform_check");
}
