#ifndef ONSET_DETECTOR_H
#define ONSET_DETECTOR_H

#include <jni.h>
#include "chrono.h"
#include "WavAudioPlayer.h"


class OnsetDetector {
public:
    OnsetDetector(JavaVM* vm, jobject activityObj);
    void updateAccelerometerData(float x, float y, float z);
    void setAudioPlayer(WavAudioPlayer* player);
    void setLastTouchTime(int64_t touchTime);  // Set by JNI method on touch event



private:
    Chrono chrono;
    WavAudioPlayer* audioPlayer;
    void sendValuesToJava(float magnitude, float detectionValue);
    void triggerOnsetDetection();

    float prevMagnitude;
    float prevDetectionValue;
    const float alpha =0.10f; /*0.15f;*/
    const float threshold = 0.15f;/*0.25f;*/
    int lastDetectionTime = 0;
    int cooldownTime = 0;
    JavaVM* javaVM;
    jobject mainActivityObj;

    int64_t lastTouchTime = 0;               // Timestamp of the last touch
    int64_t pendingDetectionTime = -1;       // Timestamp of the last peak detection
    const int syncThreshold = 250;            // Max allowable time (ms) between peak and touch for synchronization
};

#endif // ONSET_DETECTOR_H
