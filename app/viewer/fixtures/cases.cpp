#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

struct Size {
    const char* name;
    int value;
};

struct Mode {
    const char* name;
    int value;
};

struct Code {
    const char* name;
    int value;
};

constexpr Size SIZES[] = {{"EMPTY", 0}, {"SMALL", 1}, {"LARGE", 8}};
constexpr Mode MODES[] = {{"READ", 0}, {"WRITE", 1}, {"APPEND", 2}};
constexpr Code CODES[] = {{"ISO_IR_6", 6}, {"ISO_IR_100", 100}, {"ISO_IR_192", 192}};

constexpr bool isValid(const Size& size, const Mode& mode) {
    return !(size.value == 8 && mode.value == 2);
}

}

KT_SCENARIO(OpenFile, int size)
{
    KT_STEP(1, "Open the file.") {
        KT_CRITERIA_TRUE(1, "The file opens.", read(size) > 0);
    }
}

KT_SCENARIO(WriteBlock, int mode)
{
    KT_STEP(1, "Write the block.") {
        KT_CRITERIA_EQUAL(1, "The block is written.", read(mode), mode);
    }
}

KT_SCENARIO(CloseFile)
{
    KT_STEP(1, "Close the file.") {
        KT_CRITERIA_TRUE(1, "The file closes.", read(1) == 1);
    }
}

KT_TEST_CASES_IF(FX_CASES_FILE, "Each size and mode opens, writes and closes.", isValid,
                 (const Size& size, SIZES), (const Mode& mode, MODES))
{
    KT_RUN_SCENARIO(1, OpenFile, size.value);
    if (mode.value != 0) {
        KT_RUN_SCENARIO(2, WriteBlock, mode.value);
    }
    KT_RUN_SCENARIO(3, CloseFile);
}

KT_TEST_CASES(FX_CASES_CODE, "Each code decodes.", (const Code& code, CODES))
{
    KT_CRITERIA_EQUAL(1, "The code matches.", read(code.value), code.value);
}

KT_TEST(FX_CASES_PLAIN, "Opens two files with one scenario.")
{
    KT_RUN_SCENARIO(1, OpenFile, 1);
    KT_RUN_SCENARIO(2, OpenFile, 2);
    KT_CRITERIA_TRUE(3, "Both files are open.", read(1) == 1);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
