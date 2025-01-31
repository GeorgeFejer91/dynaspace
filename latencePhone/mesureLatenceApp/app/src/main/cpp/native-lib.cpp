#include <jni.h>
#include "WavAudioPlayer.h"
#include <vector>
#include <memory>
#include <cstring>
#include "onsetDetector.h"

std::unique_ptr<OnsetDetector> onsetDetector;
std::unique_ptr<WavAudioPlayer> audioPlayer;

JavaVM* javaVM = nullptr;
jobject mainActivityObj = nullptr;

extern "C"
JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM* vm, void* reserved) {
    javaVM = vm;
    return JNI_VERSION_1_6;
}

extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_createEngine(JNIEnv *env, jobject thiz) {
    if (mainActivityObj == nullptr) {
        mainActivityObj = env->NewGlobalRef(thiz);
    }
    // Initialize any engine components here if necessary
}


extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_initializeOnsetDetector(JNIEnv *env, jobject thiz) {
    if (onsetDetector == nullptr) {
        onsetDetector = std::make_unique<OnsetDetector>(javaVM, env->NewGlobalRef(thiz));
    }
}

extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_updateAccelerometerData(JNIEnv *env, jobject thiz, jfloat x, jfloat y, jfloat z) {
    if (onsetDetector) {
        onsetDetector->updateAccelerometerData(x, y, z);
    }
}

extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_createUriAudioPlayer(JNIEnv *env, jobject thiz, jbyteArray byteArray, jint sampleRate, jint channelCount, jint randomDelay) {
    jbyte* nativeByteArray = env->GetByteArrayElements(byteArray, nullptr);
    jsize length = env->GetArrayLength(byteArray);

    std::vector<int16_t> audioData(length / sizeof(int16_t));
    std::memcpy(audioData.data(), nativeByteArray, length);

    audioPlayer = std::make_unique<WavAudioPlayer>(audioData, sampleRate, channelCount, javaVM, mainActivityObj, randomDelay);

    env->ReleaseByteArrayElements(byteArray, nativeByteArray, 0);

    // If OnsetDetector is initialized, set the audio player
    if (onsetDetector) {
        onsetDetector->setAudioPlayer(audioPlayer.get());
    }
}


extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_stopAudioPlayer(JNIEnv *env, jobject thiz) {
    if (audioPlayer) {
        audioPlayer->stopStream();
        audioPlayer.reset();
    }
}
