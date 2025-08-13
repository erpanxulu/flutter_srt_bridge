#include <jni.h>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
#include <arpa/inet.h>
#include <srt/srt.h>

// Simple ring buffer-ish push via JNI callback.
// We'll call a Kotlin method: onSrtData(byte[] chunk, int len)

static JavaVM* g_vm = nullptr;
static jclass g_bridgeClass = nullptr;
static jmethodID g_onData = nullptr;
static std::atomic<bool> g_running(false);
static std::thread g_worker;

extern "C" jint JNI_OnLoad(JavaVM* vm, void*) {
  g_vm = vm;
  return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_flutter_1srt_1bridge_SrtNative_init(JNIEnv* env, jclass clazz) {
  g_bridgeClass = (jclass) env->NewGlobalRef(clazz);
  g_onData = env->GetStaticMethodID(g_bridgeClass, "onSrtData", "([BI)V");
  srt_startup();
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_flutter_1srt_1bridge_SrtNative_stop(JNIEnv* env, jclass) {
  g_running = false;
  if (g_worker.joinable()) g_worker.join();
}

static bool setSockOpt(int sock, SRT_SOCKOPT opt, int val) {
  return srt_setsockopt(sock, 0, opt, &val, sizeof(val)) == 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_flutter_1srt_1bridge_SrtNative_start(JNIEnv* env, jclass, jstring jurl) {
  if (g_running) return true;
  const char* url = env->GetStringUTFChars(jurl, nullptr);

  // Very simple srt://host:port parser (host=ip only for brevity)
  // Expect: srt://<ip>:<port>
  std::string surl(url);
  env->ReleaseStringUTFChars(jurl, url);

  if (surl.rfind("srt://", 0) != 0) return false;
  std::string hostport = surl.substr(6);
  auto pos = hostport.find(':');
  if (pos == std::string::npos) return false;
  std::string host = hostport.substr(0, pos);
  int port = std::stoi(hostport.substr(pos + 1));

  g_running = true;

  g_worker = std::thread([host, port]() {
    JNIEnv* env = nullptr;
    g_vm->AttachCurrentThread(&env, nullptr);

    int sock = srt_create_socket();
    if (sock == SRT_INVALID_SOCK) { g_running = false; g_vm->DetachCurrentThread(); return; }

    // Low-latency tuning (adjust to taste)
    int latency_ms = 80;                 // SRTO_LATENCY (sender+recv)
    setSockOpt(sock, SRTO_RCVLATENCY, latency_ms);
    setSockOpt(sock, SRTO_PEERLATENCY, latency_ms);
    int tlpktdrop = 1; setSockOpt(sock, SRTO_TLPKTDROP, tlpktdrop);
    int sndbuf = 2*1024*1024; setSockOpt(sock, SRTO_SNDBUF, sndbuf);
    int rcvbuf = 4*1024*1024; setSockOpt(sock, SRTO_RCVBUF, rcvbuf);

    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &sa.sin_addr);

    if (srt_connect(sock, (sockaddr*)&sa, sizeof sa) == SRT_ERROR) {
      srt_close(sock); g_running = false; g_vm->DetachCurrentThread(); return;
    }

    const int CHUNK = 1316; // TS packet multiple (7*188=1316) usually good
    std::vector<char> buf(CHUNK);

    while (g_running) {
      int n = srt_recvmsg(sock, buf.data(), CHUNK);
      if (n == SRT_ERROR) break;
      if (n > 0) {
        jbyteArray arr = env->NewByteArray(n);
        env->SetByteArrayRegion(arr, 0, n, (jbyte*)buf.data());
        env->CallStaticVoidMethod(g_bridgeClass, g_onData, arr, n);
        env->DeleteLocalRef(arr);
      }
    }

    srt_close(sock);
    g_running = false;
    g_vm->DetachCurrentThread();
  });

  return true;
}
