// Writes slowly (1 to 3 seconds per STEP) so the viewer can be watched while the file grows (ST-037, 038, 042).
// Not run by the build skill; run it by hand with --output.
#include "kiotty_test.hpp"

#include <chrono>
#include <thread>

namespace {

volatile int offset = 0;

int read(int value) {
    return value + offset;
}

void wait(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

}

KT_SUITE(DEMO_NETWORK, "DEMO_NET_*");
KT_SUITE(DEMO_STORAGE, "DEMO_DISK_*");

KT_TEST(DEMO_NET_CONNECT, "Connects to the server.")
{
    KT_STEP(1, "Open the socket.") {
        wait(1500);
        KT_CRITERIA_TRUE(1, "The socket is open.", read(1) == 1);
    }
    KT_STEP(2, "Send the hello message.") {
        wait(2000);
        KT_CRITERIA_EQUAL(2, "The server answers 200.", read(200), 200);
    }
}

KT_TEST(DEMO_NET_TIMEOUT, "Waits for a slow answer.")
{
    KT_STEP(1, "Send the request.") {
        wait(2000);
        KT_CRITERIA_TRUE(1, "The request is sent.", true);
    }
    KT_STEP(2, "Wait for the answer.") {
        wait(3000);
        KT_CRITERIA_NO_MORE_THAN(2, "The answer comes within 2500 ms.", read(3000), 2500);
    }
}

KT_TEST(DEMO_NET_RETRY, "Retries three times.")
{
    KT_STEP(1, "First try.") {
        wait(1000);
        KT_CRITERIA_TRUE(1, "The first try ends.", true);
    }
    KT_STEP(2, "Second try.") {
        wait(1000);
        KT_CRITERIA_TRUE(2, "The second try ends.", true);
    }
    KT_STEP(3, "Third try.") {
        wait(1000);
        KT_CRITERIA_EQUAL(3, "Three tries were made.", read(3), 3);
    }
}

KT_TEST(DEMO_DISK_PREPARE, "Prepares the disk.")
{
    wait(2000);
    KT_CRITERIA_LARGER_THAN(1, "Free space is more than 100 MB.", read(512), 100);
}

KT_POST_CONDITION(DEMO_DISK_PREPARE, "Removes the prepared files.")
{
    wait(1000);
}

KT_TEST(DEMO_DISK_WRITE, "Writes a file.")
{
    auto disk = KT_PRE_CONDITION(DEMO_DISK_PREPARE);
    KT_CHECK_PRECONDITION(1, disk);
    KT_STEP(1, "Write 1 MB.") {
        wait(2500);
        KT_CRITERIA_EQUAL(1, "1048576 bytes are written.", read(1048576), 1048576);
    }
    KT_STEP(2, "Flush.") {
        wait(1500);
        KT_CRITERIA_TRUE(2, "The flush succeeds.", true);
    }
}

KT_TEST(DEMO_DISK_SPEED, "Measures the write speed.")
{
    auto disk = KT_PRE_CONDITION(DEMO_DISK_PREPARE);
    KT_CHECK_PRECONDITION(1, disk);
    wait(3000);
    KT_CRITERIA_NEAR(1, "The speed is near 100 MB/s.", read(80) * 1.0, 100.0, 5.0);
}

KT_TEST(DEMO_CALC_RANGE, "Checks the sensor range.")
{
    KT_STEP(1, "Read the sensor.") {
        wait(1500);
        KT_CRITERIA_IN_CLOSED_RANGE(1, "The value is between 10 and 20.", read(15), 10, 20);
    }
    KT_STEP(2, "Read it again.") {
        wait(1500);
        KT_CRITERIA_IN_CLOSED_RANGE(2, "The value is still in range.", read(25), 10, 20);
    }
}

KT_TEST(DEMO_CALC_FINAL, "Finishes the run.")
{
    wait(2000);
    KT_CRITERIA_NOT_EQUAL(1, "The result is not zero.", read(7), 0);
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
