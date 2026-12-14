// Search, Suite and status filters (ST-040, 041, 046): six TESTs pass and three fail.
// Suite A has one failed TEST; Suite names include NET_IO, net_cache and DISK for the Suite search.
#include "kiotty_test.hpp"

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

}

KT_SUITE(A, "UNIT_FILE_*");
KT_SUITE(B, "UNIT_FILE_02", "UNIT_CTX_*");
KT_SUITE(C, "C_*");
KT_SUITE(NET_IO, "NET_IO_*");
KT_SUITE(net_cache, "NET_CACHE_*");
KT_SUITE(DISK, "DISK_*");

KT_TEST(UNIT_FILE_01, "Reads a file.")
{
    KT_CRITERIA_EQUAL(1, "The size is 3.", read(3), 3);
}

KT_TEST(UNIT_FILE_02, "Writes a file.")
{
    KT_CRITERIA_EQUAL(1, "The size is 4.", read(3), 4);
}

KT_TEST(UNIT_CTX_01, "Makes a context.")
{
    KT_CRITERIA_TRUE(1, "The context is ready.", read(1) == 1);
}

KT_TEST(NET_IO_01, "Sends a packet.")
{
    KT_CRITERIA_EQUAL(1, "One packet is sent.", read(1), 1);
}

KT_TEST(NET_CACHE_01, "Caches an answer.")
{
    KT_CRITERIA_EQUAL(1, "Two answers are cached.", read(1), 2);
}

KT_TEST(DISK_01, "Finds the disk.")
{
    KT_CRITERIA_TRUE(1, "The disk is found.", read(1) == 1);
}

KT_TEST(C_01, "First C test.")
{
    KT_CRITERIA_EQUAL(1, "The value is 5.", read(5), 5);
}

KT_TEST(C_02, "Second C test.")
{
    KT_CRITERIA_LARGER_THAN(1, "The value is larger than 5.", read(5), 5);
}

KT_TEST(OTHER_01, "Belongs to no Suite.")
{
    KT_CRITERIA_EQUAL(1, "The value is 0.", read(0), 0);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
