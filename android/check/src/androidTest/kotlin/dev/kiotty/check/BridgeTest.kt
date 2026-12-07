package dev.kiotty.check

import dev.kiotty.test.KiottyLibrary
import dev.kiotty.test.KiottyTestRunner
import org.junit.Test
import org.junit.runner.RunWith

class BridgeTest {
    @Test
    fun bridgeMatchesReport() = BridgeChecks.checkBridgeMatchesReport()

    @Test
    fun bridgeErrors() = BridgeChecks.checkBridgeErrors()

    @Test
    fun runnerReportsEachTest() = BridgeChecks.checkRunner()
}

@RunWith(KiottyTestRunner::class)
@KiottyLibrary("kiotty_check", suite = "GOOD_SUITE")
class GoodNativeTests
