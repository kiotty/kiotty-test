package dev.kiotty.check

import dev.kiotty.test.KiottyNative
import dev.kiotty.test.KiottyTestRunner
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.runner.JUnitCore
import org.junit.runner.Request
import java.io.File

object BridgeChecks {
    private const val LIBRARY = "kiotty_check"

    private fun readReport(): Pair<Int, String> {
        System.loadLibrary(LIBRARY)
        val file = File.createTempFile("kiotty_report", ".txt")
        val exitCode = ReportProbe.report(file.absolutePath)
        val report = file.readText(Charsets.UTF_8)
        file.delete()
        return Pair(exitCode, report)
    }

    private fun splitBlocks(report: String): List<String> {
        val blocks = mutableListOf<StringBuilder>()
        report.lines().drop(1).filter { it.isNotEmpty() }.forEach { line ->
            if (line.startsWith("FAIL ")) {
                blocks.add(StringBuilder(line))
            } else {
                blocks.last().append('\n').append(line)
            }
        }
        return blocks.map { it.toString() }
    }

    fun checkBridgeMatchesReport() {
        val (exitCode, report) = readReport()
        assertEquals(1, exitCode)
        val entries = KiottyNative.list(null)!!
        val failures = entries.indices.mapNotNull { position -> KiottyNative.run(position) }
        KiottyNative.finish()
        assertTrue(report, report.startsWith("RESULT total=${entries.size} passed=${entries.size - failures.size} failed=${failures.size}\n"))
        assertEquals(splitBlocks(report), failures.map { it.split('\t')[0] })
        val badFailure = failures.first { it.contains("UNIT_BAD_01") }.split('\t')
        assertTrue(badFailure[1], badFailure[1].endsWith("report_fail_tests.cpp"))
        assertEquals("7", badFailure[2])
        val badEntry = entries.first { it.startsWith("TEST\tUNIT_BAD_01\t") }.split('\t')
        assertEquals(listOf("TEST", "UNIT_BAD_01", "실패하는 선행 조건이다."), badEntry.take(3))
        assertTrue(entries.any { it.startsWith("POST\tUNIT_BAD_01\t") })
        // UT-32: the 300 byte values reach the message in full.
        val longFailure = failures.single { it.contains("UNIT_LONG_01") }
        assertTrue(longFailure, longFailure.contains("expected=\"${"x".repeat(299)}2\" actual=\"${"x".repeat(299)}1\""))
        // UT-32 (CR-017): cases are listed by case ID in order, and a failed scenario case carries the SCENARIO line.
        val caseEntries = entries.filter { it.contains("\tJNI_CASES[") }.map { it.split('\t')[1] }
        assertEquals(listOf("JNI_CASES[A]", "JNI_CASES[B]"), caseEntries)
        val caseFailure = failures.single { it.contains("JNI_CASES[") }
        assertTrue(caseFailure, caseFailure.startsWith("FAIL JNI_CASES[B] \"Each letter is probed.\"\n  SCENARIO 1 Probe at "))
        assertTrue(caseFailure, caseFailure.split('\t')[1].endsWith("case_tests.cpp"))
    }

    fun checkBridgeErrors() {
        System.loadLibrary(LIBRARY)
        val error = assertThrows(IllegalStateException::class.java) { KiottyNative.list("MISSING_SUITE") }
        assertEquals("unknown suite", error.message)
        val count = KiottyNative.list(null)!!.size
        assertThrows(IndexOutOfBoundsException::class.java) { KiottyNative.run(count) }
        assertThrows(IndexOutOfBoundsException::class.java) { KiottyNative.run(-1) }
        KiottyNative.finish()
        val good = KiottyNative.list("GOOD_SUITE")!!
        assertEquals(1, good.size)
        assertNull(KiottyNative.run(0))
        KiottyNative.finish()
    }

    fun checkRunner() {
        val runner = KiottyTestRunner(ReportTargets::class.java)
        val names = runner.description.children.map { it.methodName }
        assertEquals(9, names.size)
        assertTrue(names.toString(), names.contains("UNIT_BAD_01 (후행) 실패한 선행 조건을 정리한다."))
        assertTrue(names.toString(), names.contains("UNIT_GOOD_01 통과하는 테스트다."))
        val result = JUnitCore().run(Request.runner(runner))
        assertEquals(9, result.runCount)
        assertEquals(7, result.failureCount)
        result.failures.forEach { failure ->
            assertTrue(failure.exception is AssertionError)
            val fileName = failure.exception.stackTrace[0].fileName
            assertTrue(fileName, fileName == "report_fail_tests.cpp" || fileName == "long_value_tests.cpp" || fileName == "case_tests.cpp")
        }
        val first = result.failures.first { it.description.methodName == "UNIT_BAD_01 실패하는 선행 조건이다." }
        assertEquals(7, first.exception.stackTrace[0].lineNumber)
        assertTrue(first.exception.message!!.contains("CRITERIA 1 IS_FALSE"))
        val missingAnnotation = assertThrows(IllegalStateException::class.java) { KiottyTestRunner(UnannotatedTargets::class.java) }
        assertTrue(missingAnnotation.message!!.contains("@KiottyLibrary"))
        assertThrows(IllegalStateException::class.java) { KiottyTestRunner(MissingSuiteTargets::class.java) }
    }
}
