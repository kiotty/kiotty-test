package dev.kiotty.test

import org.junit.runner.Description
import org.junit.runner.Runner
import org.junit.runner.notification.Failure
import org.junit.runner.notification.RunNotifier

class KiottyTestRunner(private val testClass: Class<*>) : Runner() {
    private class Entry(val line: String, val id: String, val description: Description)

    private val suite: String?
    private val entries: List<Entry>

    init {
        val library = testClass.getAnnotation(KiottyLibrary::class.java)
            ?: throw IllegalStateException("@KiottyLibrary is required on ${testClass.name}")
        System.loadLibrary(library.name)
        suite = library.suite.ifEmpty { null }
        entries = listLines().map { line -> toEntry(line) }
    }

    private fun listLines(): List<String> {
        val lines = KiottyNative.list(suite)
            ?: throw IllegalStateException("kiotty-test could not list the tests of ${testClass.name}")
        return lines.toList()
    }

    private fun toEntry(line: String): Entry {
        val fields = line.split('\t')
        val label = if (fields[0] == "POST") "${fields[1]} (후행) ${fields[2]}" else "${fields[1]} ${fields[2]}"
        return Entry(line, fields[1], Description.createTestDescription(testClass, label))
    }

    override fun getDescription(): Description {
        val description = Description.createSuiteDescription(testClass)
        entries.forEach { description.addChild(it.description) }
        return description
    }

    override fun run(notifier: RunNotifier) {
        try {
            val lines = listLines()
            if (lines != entries.map { it.line }) {
                val error = IllegalStateException("kiotty-test list changed between discovery and run of ${testClass.name}")
                entries.forEach { notifier.fireTestFailure(Failure(it.description, error)) }
                return
            }
            entries.forEachIndexed { position, entry -> runEntry(notifier, position, entry) }
        } finally {
            KiottyNative.finish()
        }
    }

    private fun runEntry(notifier: RunNotifier, position: Int, entry: Entry) {
        notifier.fireTestStarted(entry.description)
        val failure = KiottyNative.run(position)
        if (failure != null) {
            val fields = failure.split('\t')
            val error = AssertionError(fields[0])
            val file = fields[1].substringAfterLast('/').substringAfterLast('\\')
            error.stackTrace = arrayOf(StackTraceElement("kiotty", entry.id, file, fields[2].toInt()))
            notifier.fireTestFailure(Failure(entry.description, error))
        }
        notifier.fireTestFinished(entry.description)
    }
}
