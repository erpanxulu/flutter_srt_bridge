import 'package:flutter/services.dart';

class FlutterSrtBridge {
  static const _ch = MethodChannel('flutter_srt_bridge');

  /// Returns the local HTTP URL (e.g. http://127.0.0.1:8134/live.ts)
  static Future<String> start(String srtUrl) async {
    final url = await _ch.invokeMethod<String>('start', {'url': srtUrl});
    if (url == null) throw Exception('Failed to start');
    return url;
  }

  static Future<void> stop() => _ch.invokeMethod('stop');
}
