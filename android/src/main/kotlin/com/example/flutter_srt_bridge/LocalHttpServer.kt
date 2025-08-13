package com.example.flutter_srt_bridge

import java.io.BufferedOutputStream
import java.io.InputStream
import java.net.ServerSocket
import java.net.Socket
import java.util.concurrent.Executors

object LocalHttpServer {
    private var running = false
    private val pool = Executors.newCachedThreadPool()
    private const val PORT = 8134

    fun url(): String = "http://127.0.0.1:$PORT/live.ts"

    fun start() {
        if (running) return
        running = true
        Thread {
            ServerSocket(PORT, 1).use { server ->
                while (running) {
                    val client = server.accept()
                    pool.execute { handleClient(client, LocalStreamPipe.input) }
                }
            }
        }.start()
    }

    fun stop() {
        running = false
        LocalStreamPipe.close()
        pool.shutdownNow()
    }

    private fun handleClient(socket: Socket, stream: InputStream) {
        socket.use { s ->
            val out = BufferedOutputStream(s.getOutputStream())
            val header = """
                HTTP/1.1 200 OK
                Content-Type: video/mp2t
                Cache-Control: no-cache
                Connection: close
                Transfer-Encoding: chunked

            """.trimIndent().replace("\n", "\r\n")
            out.write(header.toByteArray())
            out.flush()

            val buf = ByteArray(8 * 1024)
            try {
                while (true) {
                    val n = stream.read(buf)
                    if (n <= 0) break
                    // Chunked transfer
                    val hex = Integer.toHexString(n) + "\r\n"
                    out.write(hex.toByteArray())
                    out.write(buf, 0, n)
                    out.write("\r\n".toByteArray())
                    out.flush()
                }
                out.write("0\r\n\r\n".toByteArray())
                out.flush()
            } catch (_: Exception) { /* client gone */ }
        }
    }
}
