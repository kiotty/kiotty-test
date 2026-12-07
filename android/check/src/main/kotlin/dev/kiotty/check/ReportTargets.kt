package dev.kiotty.check

import dev.kiotty.test.KiottyLibrary

@KiottyLibrary("kiotty_check")
class ReportTargets

@KiottyLibrary("kiotty_check", suite = "MISSING_SUITE")
class MissingSuiteTargets

class UnannotatedTargets
