#include <jni.h>
#include "WavAudioPlayer.h"
#include <vector>
#include <memory>
#include <cstring>
#include "onsetDetector.h"
#include "rand.h"


std::unique_ptr<RandGenerator> randGenerator;
std::unique_ptr<OnsetDetector> onsetDetector;
std::unique_ptr<WavAudioPlayer> audioPlayer;

JavaVM* javaVM = nullptr;
jobject mainActivityObj = nullptr;


extern std::unique_ptr<OnsetDetector> onsetDetector;



extern "C"
JNIEXPORT jlong JNICALL
Java_com_example_osc_MainActivity_initRandGenerator(JNIEnv* env, jobject thiz) {
    randGenerator = std::make_unique<RandGenerator>();
    return reinterpret_cast<jlong>(randGenerator.get());
}

// JNI method to get ValuesInRange from RandGenerator
extern "C"
JNIEXPORT jintArray JNICALL
Java_com_example_osc_MainActivity_getValuesInRange(JNIEnv* env, jobject thiz, jlong ptr) {
    RandGenerator* generator = reinterpret_cast<RandGenerator*>(ptr);
    const auto& values = generator->getValuesInRange();

    jintArray result = env->NewIntArray(values.size());
    env->SetIntArrayRegion(result, 0, values.size(), values.data());
    return result;
}

// JNI method to get BooleanVector from RandGenerator
extern "C"
JNIEXPORT jbooleanArray JNICALL
Java_com_example_osc_MainActivity_getBooleanVector(JNIEnv* env, jobject thiz, jlong ptr) {
    RandGenerator* generator = reinterpret_cast<RandGenerator*>(ptr);
    const auto& booleans = generator->getBooleanVector();

    jbooleanArray result = env->NewBooleanArray(booleans.size());
    jboolean bools[booleans.size()];
    for (size_t i = 0; i < booleans.size(); ++i) {
        bools[i] = booleans[i];
    }
    env->SetBooleanArrayRegion(result, 0, booleans.size(), bools);
    return result;
}

// JNI method to get EqualDistributionValues from RandGenerator
extern "C"
JNIEXPORT jintArray JNICALL
Java_com_example_osc_MainActivity_getEqualDistributionValues(JNIEnv* env, jobject thiz, jlong ptr) {
    RandGenerator* generator = reinterpret_cast<RandGenerator*>(ptr);
    const auto& values = generator->getEqualDistributionValues();

    jintArray result = env->NewIntArray(values.size());
    env->SetIntArrayRegion(result, 0, values.size(), values.data());
    return result;
}

extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_setLastTouchTime(JNIEnv *env, jobject thiz, jlong touchTime) {
    if (onsetDetector) {
        onsetDetector->setLastTouchTime(static_cast<int64_t>(touchTime));
    }
}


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


extern "C"
JNIEXPORT void JNICALL
Java_com_example_osc_MainActivity_startFadeOut(JNIEnv *env, jobject thiz, jint fadeOutDurationMs) {
    if (audioPlayer) {
        audioPlayer->fadeOutAndStop(fadeOutDurationMs);
    }
}

extern "C"
JNIEXPORT jboolean JNICALL
Java_com_example_osc_MainActivity_isAudioPlayerRunning(JNIEnv *env, jobject thiz) {
    if (audioPlayer) {
        return audioPlayer->isRunning();  // Call the isRunning method
    }
    return false;  // If the audioPlayer is not initialized, return false
}