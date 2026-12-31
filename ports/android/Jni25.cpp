#include <jni.h>
#include <stdint.h>
#include "aid25.h"

// Paths are private app paths, codes are ASCII and words/context are BMP Han.
// JNI modified UTF-8 and UTF-8 coincide on this restricted domain.
namespace {
struct Utf {
    JNIEnv *env;
    jstring value;
    const char *p;
    Utf(JNIEnv *e, jstring s) : env(e), value(s),
        p(s && !e->ExceptionCheck() ? e->GetStringUTFChars(s, nullptr) : nullptr) {}
    ~Utf() { if (p) env->ReleaseStringUTFChars(value, p); }
};
void *handle(jlong id) { return reinterpret_cast<void *>(static_cast<uintptr_t>(id)); }
}
#define JNI25(fn) Java_com_ime8814_android_Aid25Native_##fn
extern "C" JNIEXPORT jlong JNICALL JNI25(open)(JNIEnv *e, jclass, jstring root) {
    Utf path(e, root);
    return path.p ? static_cast<jlong>(reinterpret_cast<uintptr_t>(aid25_open(path.p))) : 0;
}
extern "C" JNIEXPORT void JNICALL JNI25(close)(JNIEnv *, jclass, jlong id) {
    if (id) aid25_close(handle(id));
}
extern "C" JNIEXPORT void JNICALL JNI25(reset)(JNIEnv *, jclass, jlong id) {
    if (id) aid25_reset(handle(id));
}
extern "C" JNIEXPORT jint JNICALL JNI25(tap)(JNIEnv *e, jclass, jlong id,
        jstring pin, jstring word, jstring left) {
    Utf code(e, pin), choice(e, word), before(e, left);
    return id && code.p && choice.p && before.p
        ? aid25_tap(handle(id), code.p, choice.p, before.p) : 0;
}
extern "C" JNIEXPORT void JNICALL JNI25(step)(JNIEnv *, jclass, jlong id) {
    if (id) aid25_step(handle(id));
}
extern "C" JNIEXPORT jint JNICALL JNI25(undo)(JNIEnv *, jclass, jlong id) {
    return id ? aid25_undo(handle(id)) : 0;
}
extern "C" JNIEXPORT jstring JNICALL JNI25(hint)(JNIEnv *e, jclass, jlong id, jstring pin, jstring left) {
    Utf code(e, pin), before(e, left);
    char out[16]{};
    if (!id || !code.p || !before.p || aid25_hint(handle(id), code.p, before.p, out) != 1) return nullptr;
    out[sizeof(out)-1] = '\0';
    return e->NewStringUTF(out);
}
