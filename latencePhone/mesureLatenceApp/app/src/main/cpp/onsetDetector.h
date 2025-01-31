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


private:
    Chrono chrono;
    WavAudioPlayer* audioPlayer;
    void sendValuesToJava(float magnitude, float detectionValue);
    void triggerOnsetDetection();

    float prevMagnitude;
    float prevDetectionValue;
    const float alpha = 0.95f;
    const float threshold = 6.5f;
    int lastDetectionTime = 0;
    int cooldownTime = 0;
    JavaVM* javaVM;
    jobject mainActivityObj;
};

#endif // ONSET_DETECTOR_H
