package dev.kiotty.test

object KiottyNative {
    @JvmStatic
    external fun list(suite: String?): Array<String>?

    @JvmStatic
    external fun run(position: Int): String?

    @JvmStatic
    external fun finish()
}
