#ifndef WAV_AUDIO_PLAYER_H
#define WAV_AUDIO_PLAYER_H

#include <vector>
#include <memory>
#include <oboe/Oboe.h>
#include <jni.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "VibrationController.h"
#include "chrono.h"

class WavAudioPlayer : public oboe::AudioStreamCallback {
public:
    WavAudioPlayer(const std::vector<int16_t>& audioData, int sampleRate, int channelCount, JavaVM* vm, jobject mainActivityObj,int randomDelay);
    ~WavAudioPlayer();
    void resumePlayback();
    void stopStream();
    bool isVibrationCompleted = false;
    int getChronoTime() const;
    void fadeOutAndStop(int fadeOutDurationMs);
    bool isRunning();


private:
    void loadWavData(const std::vector<int16_t>& audioData, int sampleRate, int channelCount);
    void createAudioStream();
    void runAudioStream();
    void runVibration();

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream* oboeStream, void* audioData, int32_t numFrames) override;

    std::vector<int16_t> audioBuffer;
    struct {
        int sampleRate;
        int numChannels;
        int bitsPerSample;
        int byteRate;
        int blockAlign;
        int dataSize;
    } header;

    std::shared_ptr<oboe::AudioStream> stream;
    int bufferIndex;
    bool isPaused;
    bool stopFlag = false;

    std::thread audioThread;
    std::thread vibrationThread;
    std::mutex mutex;
    std::condition_variable cv;

    VibrationController vibrationController;
    Chrono chrono;
    int randomDelay;  // New variable to hold the delay between audio and vibration

};

#endif // WAV_AUDIO_PLAYER_H
