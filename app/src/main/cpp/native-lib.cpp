#include <jni.h>

#include <memory>
#include <string>

#include "AudioEngine.h"

static std::shared_ptr<AudioEngine> gEngine;

static AudioEngine* engine() { return gEngine.get(); }

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_example_stagekit_NativeAudio_start(JNIEnv*, jobject) {
    if (!gEngine) gEngine = std::make_shared<AudioEngine>();
    return gEngine->start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_stop(JNIEnv*, jobject) {
    if (gEngine) {
        gEngine->stop();
        gEngine.reset();
    }
}

JNIEXPORT jint JNICALL
Java_com_example_stagekit_NativeAudio_loadSoundFont(JNIEnv* env, jobject, jstring path) {
    if (!engine()) return -1;
    const char* c = env->GetStringUTFChars(path, nullptr);
    std::string p(c ? c : "");
    if (c) env->ReleaseStringUTFChars(path, c);
    return engine()->loadSoundFont(p);
}

JNIEXPORT jstring JNICALL
Java_com_example_stagekit_NativeAudio_presetName(JNIEnv* env, jobject, jint index) {
    std::string n = engine() ? engine()->presetName(index) : "";
    return env->NewStringUTF(n.c_str());
}

JNIEXPORT jboolean JNICALL
Java_com_example_stagekit_NativeAudio_setPreset(JNIEnv*, jobject, jint ch, jint index) {
    return (engine() && engine()->setPreset(ch, index)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_noteOn(JNIEnv*, jobject, jint ch, jint key, jint vel) {
    if (engine()) engine()->noteOn(ch, key, vel);
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_noteOff(JNIEnv*, jobject, jint ch, jint key) {
    if (engine()) engine()->noteOff(ch, key);
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_control(JNIEnv*, jobject, jint ch, jint cc, jint value) {
    if (engine()) engine()->control(ch, cc, value);
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_pitchBend(JNIEnv*, jobject, jint ch, jint value14) {
    if (engine()) engine()->pitchBend(ch, value14);
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_allNotesOff(JNIEnv*, jobject) {
    if (engine()) engine()->allNotesOff();
}

JNIEXPORT void JNICALL
Java_com_example_stagekit_NativeAudio_setVolume(JNIEnv*, jobject, jfloat v) {
    if (engine()) engine()->setVolume(v);
}

JNIEXPORT jint JNICALL
Java_com_example_stagekit_NativeAudio_sampleRate(JNIEnv*, jobject) {
    return engine() ? engine()->sampleRate() : 0;
}

}  // extern "C"
