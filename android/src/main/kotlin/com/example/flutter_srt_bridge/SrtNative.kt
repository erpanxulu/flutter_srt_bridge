package com.example.flutter_srt_bridge

object SrtNative {
    init { System.loadLibrary("srt_bridge") }

    @JvmStatic external fun init()
    @JvmStatic external fun start(url: String): Boolean
    @JvmStatic external fun stop()

    // Called from native on every SRT recv chunk
    @JvmStatic fun onSrtData(data: ByteArray, len: Int) {
        LocalStreamPipe.feed(data, len)
    }
}