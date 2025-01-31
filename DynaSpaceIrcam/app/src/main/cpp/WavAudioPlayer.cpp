#include "WavAudioPlayer.h"
#include <cstring>
#include <android/log.h>
#include <oboe/Oboe.h>

#define LOG_TAG "WavAudioPlayer"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

bool alternateSecond = true;
int silenceDelay = 50 ;

WavAudioPlayer::WavAudioPlayer(const std::vector<int16_t>& audioData, int sampleRate, int channelCount, JavaVM* vm, jobject mainActivityObj,int randomDelay)
        : vibrationController(vm, mainActivityObj), bufferIndex(0), isPaused(false), randomDelay(randomDelay) {
    LOGI("Initializing WavAudioPlayer");
    loadWavData(audioData, sampleRate, channelCount);
    audioThread = std::thread(&WavAudioPlayer::runAudioStream, this);
    vibrationThread = std::thread(&WavAudioPlayer::runVibration, this);
    chrono.start(); // Start the timer
}


WavAudioPlayer::~WavAudioPlayer() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        stopFlag = true;
    }
    cv.notify_all();
    if (audioThread.joinable()) {
        audioThread.join();
    }
    if (vibrationThread.joinable()) {
        vibrationThread.join();
    }
    stopStream();
}

void WavAudioPlayer::loadWavData(const std::vector<int16_t>& audioData, int sampleRate, int channelCount) {
    LOGI("Loading WAV data: sampleRate=%d, channelCount=%d", sampleRate, channelCount);



    audioBuffer.insert(audioBuffer.end(), audioData.begin(), audioData.end()); // Add the actual audio data after silence

    // Apply fade-in to the initial part of audioBuffer
    const int fadeInDurationMs = 20; // Fade-in duration in milliseconds
    int fadeInFrames = (sampleRate * fadeInDurationMs) / 1000;

    for (int frame = 0; frame < fadeInFrames && frame * channelCount < audioBuffer.size(); ++frame) {
        float fadeFactor = static_cast<float>(frame) / fadeInFrames; // Linear fade factor
        for (int channel = 0; channel < channelCount; ++channel) {
            int index = frame * channelCount + channel;
            audioBuffer[index] = static_cast<int16_t>(audioBuffer[index] * fadeFactor);
        }
    }


    header.sampleRate = sampleRate;
    header.numChannels = channelCount;
    header.bitsPerSample = 16; // Assuming 16 bits per sample for this example
    header.byteRate = sampleRate * channelCount * header.bitsPerSample / 8;
    header.blockAlign = channelCount * header.bitsPerSample / 8;
    header.dataSize = audioBuffer.size() * sizeof(int16_t);

    LOGI("WAV data loaded successfully with added silence");
}


void WavAudioPlayer::createAudioStream() {
    LOGI("Creating audio stream");
    oboe::AudioStreamBuilder builder;
    builder.setFormat(oboe::AudioFormat::I16);
    builder.setChannelCount(header.numChannels);
    builder.setSampleRate(header.sampleRate);
    builder.setCallback(this);
    builder.setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder.setSharingMode(oboe::SharingMode::Exclusive);
    builder.setBufferCapacityInFrames(128); // Adjust buffer size here if necessary

    oboe::Result result = builder.openStream(stream);
    if (result != oboe::Result::OK) {
        LOGE("Failed to open stream. Error: %s", oboe::convertToText(result));
        return;
    }

    result = stream->requestStart();
    if (result != oboe::Result::OK) {
        LOGE("Failed to start stream. Error: %s", oboe::convertToText(result));
    } else {
        LOGI("Stream started successfully with sample rate: %d, channel count: %d", header.sampleRate, header.numChannels);
    }
}

void WavAudioPlayer::runAudioStream() {
    createAudioStream();
    bool streamStarted = false;  // Track whether the stream has started

    while (true) {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [this] { return stopFlag || !isPaused; });
        if (stopFlag) break;  // Stop thread if stop is requested

        if (!isPaused && !streamStarted) {
            LOGI("Starting audio stream...");
            stream->requestStart();  // Start the stream only once
            streamStarted = true;

            // Pre-prime with silence to ensure the audio device is ready
            std::this_thread::sleep_for(std::chrono::milliseconds(silenceDelay));  // 50ms pre-prime time
        }

        // Check if sound has completed
        if (isPaused && streamStarted) {
            LOGI("Sound playback completed, stopping audio stream...");
            stream->requestStop();  // Stop the stream when sound is finished
            streamStarted = false;
            break;
        }
    }

    stream->stop();  // Ensure the stream is fully stopped
}


void WavAudioPlayer::runVibration() {
    LOGI("Vibration thread started");

    // Wait for the specified randomDelay + silenceDelay time
    std::this_thread::sleep_for(std::chrono::milliseconds(randomDelay + silenceDelay));

    if (!stopFlag) {  // Check that the player hasn't stopped
        LOGI("Triggering vibration after delay");

        // Start measuring time for vibration
        chrono.start();  // Start the chrono timer when vibration begins
        if (randomDelay!=0 ){
            vibrationController.vibrate(60);  // Vibrate for 50 milliseconds
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        isVibrationCompleted = true;  // Mark vibration as completed
    }

}

oboe::DataCallbackResult WavAudioPlayer::onAudioReady(oboe::AudioStream* oboeStream, void* audioData, int32_t numFrames) {
    auto* outputData = static_cast<int16_t*>(audioData);
    int32_t framesLeft = numFrames;

    if (bufferIndex >= (audioBuffer.size() / header.numChannels)) {
        bufferIndex = 0;  // Reset bufferIndex if we've reached the end11
    }

    while (framesLeft > 0) {
        int32_t framesToWrite = std::min<int32_t>(framesLeft, (audioBuffer.size() / header.numChannels) - bufferIndex);

        int16_t* inputBuffer = audioBuffer.data() + bufferIndex * header.numChannels;
        for (int32_t i = 0; i < framesToWrite * header.numChannels; ++i) {
            // Multiply by 1.5 and clamp the value to int16_t range
            int32_t boostedSample = static_cast<int32_t>(inputBuffer[i] * 1.25f);
            if (boostedSample > 32767) {
                boostedSample = 32767;
            } else if (boostedSample < -32768) {
                boostedSample = -32768;
            }
            outputData[i] = static_cast<int16_t>(boostedSample);
        }
        std::memcpy(outputData, inputBuffer, framesToWrite * header.numChannels * sizeof(int16_t));

        bufferIndex += framesToWrite;
        outputData += framesToWrite * header.numChannels;
        framesLeft -= framesToWrite;

        // If the buffer is fully played, stop the stream
        if (bufferIndex >= (audioBuffer.size() / header.numChannels)) {
            LOGI("Reached end of audio buffer, pausing playback...");
            isPaused = true;  // Pause the stream when buffer ends
            return oboe::DataCallbackResult::Stop;  // Stop playback after one pass
        }
    }

    return oboe::DataCallbackResult::Continue;
}

void WavAudioPlayer::resumePlayback() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        LOGI("Resuming playback");
        isPaused = false;
        bufferIndex = 0; // Reset buffer index if needed
        chrono.start(); // Restart the timer
    }
    cv.notify_all();
}
void WavAudioPlayer::stopStream() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        LOGI("Stopping audio stream");
        stopFlag = true;
    }
    cv.notify_all(); // Notify all threads to stop waiting

    // Safely join the audio thread if it's still running
    if (std::this_thread::get_id() != audioThread.get_id() && audioThread.joinable()) {
        LOGI("Joining audio thread...");
        audioThread.join();  // Make sure join() is not called on the main/UI thread
    }

    // Safely join the vibration thread if it's still running
    if (std::this_thread::get_id() != vibrationThread.get_id() && vibrationThread.joinable()) {
        LOGI("Joining vibration thread...");
        vibrationThread.join();  // Make sure join() is not called on the main/UI thread
    }

    // Close and reset the audio stream
    if (stream) {
        oboe::Result result = stream->stop();
        if (result != oboe::Result::OK) {
            LOGE("Failed to stop stream. Error: %s", oboe::convertToText(result));
        }
        stream->close();
        stream.reset();
        LOGI("Audio stream stopped and closed");
    }
}


int WavAudioPlayer::getChronoTime() const {
    return chrono.getTimer();  // Return the current timer value from chrono
}

void WavAudioPlayer::fadeOutAndStop(int fadeOutDurationMs) {
    LOGI("Starting fade-out before stopping audio");

    int fadeOutFrames = header.sampleRate * fadeOutDurationMs / 1000;  // Number of frames for fade-out
    int fadeOutStartIndex = bufferIndex;

    while (bufferIndex < fadeOutStartIndex + fadeOutFrames && bufferIndex < (audioBuffer.size() / header.numChannels)) {
        float fadeFactor = 1.0f - (float(bufferIndex - fadeOutStartIndex) / fadeOutFrames);
        fadeFactor = std::max(fadeFactor, 0.0f);  // Ensure fadeFactor never goes below 0

        for (int i = 0; i < header.numChannels; i++) {
            audioBuffer[bufferIndex * header.numChannels + i] *= fadeFactor;  // Apply fade factor
        }
        bufferIndex++;
    }

    // Stop the audio stream after fade-out is complete
    stopStream();
    LOGI("Fade-out complete, audio stopped");
}

bool WavAudioPlayer::isRunning(){
    return !isPaused;
}