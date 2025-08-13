package com.example.flutter_srt_bridge

import androidx.annotation.NonNull
import io.flutter.embedding.engine.plugins.FlutterPlugin
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel

class FlutterSrtBridgePlugin: FlutterPlugin, MethodChannel.MethodCallHandler {
  private lateinit var channel: MethodChannel

  override fun onAttachedToEngine(@NonNull binding: FlutterPlugin.FlutterPluginBinding) {
    channel = MethodChannel(binding.binaryMessenger, "flutter_srt_bridge")
    channel.setMethodCallHandler(this)
    SrtNative.init()
  }

  override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
    when (call.method) {
      "start" -> {
        val url = call.argument<String>("url")!!
        LocalHttpServer.start()
        val ok = SrtNative.start(url)
        if (ok) result.success(LocalHttpServer.url()) else result.error("SRT", "Failed to start", null)
      }
      "stop" -> {
        SrtNative.stop()
        LocalHttpServer.stop()
        result.success(null)
      }
      else -> result.notImplemented()
    }
  }

  override fun onDetachedFromEngine(@NonNull binding: FlutterPlugin.FlutterPluginBinding) {
    SrtNative.stop()
    LocalHttpServer.stop()
  }
}