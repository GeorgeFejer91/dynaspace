#include "onsetDetector.h"
#include <cmath>
#include <android/log.h>


#define LOG_TAG "OnsetDetector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

OnsetDetector::OnsetDetector(JavaVM* vm, jobject activityObj)
        : audioPlayer(nullptr), prevMagnitude(0.0f), prevDetectionValue(0.0f),
          alpha(0.5f), threshold(1.0f), cooldownTime(1000), lastDetectionTime(0) {
    this->javaVM = vm;
    this->mainActivityObj = activityObj;
}


void OnsetDetector::updateAccelerometerData(float x, float y, float z) {
    float magnitude = std::sqrt(x * x + y * y + z * z);
    float detectionValue = alpha * prevDetectionValue + (1 - alpha) * std::abs(magnitude - prevMagnitude);

    prevMagnitude = magnitude;
    prevDetectionValue = detectionValue;

    // Send values to Java for UI update
    sendValuesToJava(magnitude, detectionValue);

    // Get current time using the chrono timer
    int currentTime = chrono.getTimer();

    // Check if enough time has passed since the last detection
    if (audioPlayer && audioPlayer->isVibrationCompleted && detectionValue > threshold && (currentTime - lastDetectionTime) >= cooldownTime) {
        triggerOnsetDetection();
        lastDetectionTime = currentTime;  // Update the last detection time
    }
}

void OnsetDetector::sendValuesToJava(float magnitude, float detectionValue) {
    JNIEnv* env = nullptr;
    bool needDetach = false;
    if (javaVM->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (javaVM->AttachCurrentThread(&env, nullptr) == JNI_OK) {
            needDetach = true;
        } else {
            LOGI("Failed to attach thread for onset detection.");
            return;
        }
    }

    jclass mainActivityClass = env->GetObjectClass(mainActivityObj);
    jmethodID updateValuesMethodID = env->GetMethodID(mainActivityClass, "updateValues", "(FF)V");

    if (updateValuesMethodID != nullptr) {
        env->CallVoidMethod(mainActivityObj, updateValuesMethodID, magnitude, detectionValue);
    }

    if (needDetach) {
        javaVM->DetachCurrentThread();
    }
}

void OnsetDetector::triggerOnsetDetection() {
    JNIEnv* env = nullptr;
    bool needDetach = false;

    if (javaVM->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (javaVM->AttachCurrentThread(&env, nullptr) == JNI_OK) {
            needDetach = true;
        } else {
            LOGI("Failed to attach thread for triggering detection.");
            return;
        }
    }

    jclass mainActivityClass = env->GetObjectClass(mainActivityObj);
    jmethodID handleDetectionMethodID = env->GetMethodID(mainActivityClass, "handleDetection", "()V");
    env->CallVoidMethod(mainActivityObj, handleDetectionMethodID);

    // Get chrono time from WavAudioPlayer if available, fallback to own chrono otherwise
    int vibrationOnsetTimeDiff = -1;
    if (audioPlayer) {
        vibrationOnsetTimeDiff = audioPlayer->getChronoTime();  // Use WavAudioPlayer's chrono
    } else {
        vibrationOnsetTimeDiff = chrono.getTimer();  // Use OnsetDetector's chrono as fallback
    }

    jmethodID sendTimeDiffMethodID = env->GetMethodID(mainActivityClass, "sendTimeDifference", "(I)V");
    if (sendTimeDiffMethodID != nullptr) {
        env->CallVoidMethod(mainActivityObj, sendTimeDiffMethodID, vibrationOnsetTimeDiff);
    }

    if (needDetach) {
        javaVM->DetachCurrentThread();
    }
}

void OnsetDetector::setAudioPlayer(WavAudioPlayer* player) {
    this->audioPlayer = player;
}

