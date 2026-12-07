package dev.kiotty.test

@Retention(AnnotationRetention.RUNTIME)
@Target(AnnotationTarget.CLASS)
annotation class KiottyLibrary(val name: String, val suite: String = "")
