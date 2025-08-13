package com.example.flutter_srt_bridge

import java.io.PipedInputStream
import java.io.PipedOutputStream
import java.util.concurrent.atomic.AtomicBoolean

object LocalStreamPipe {
    private val output = PipedOutputStream()
    val input = PipedInputStream(output, 1 shl 20) // 1MB pipe buffer
    private val open = AtomicBoolean(true)

    fun feed(data: ByteArray, len: Int) {
        if (!open.get()) return
        try {
            output.write(data, 0, len)
            output.flush()
        } catch (_: Exception) { /* stream closed */ }
    }

    fun close() {
        open.set(false)
        try { output.close(); input.close() } catch (_: Exception) {}
    }
}