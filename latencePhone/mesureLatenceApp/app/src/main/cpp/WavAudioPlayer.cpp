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

    // Calculate 50ms of silence
    int silentFrames = (sampleRate * 50) / 1000; // 50ms worth of silent samples
    std::vector<int16_t> silentBuffer(silentFrames * channelCount, 0); // Create silence

    // Append the silence to the start of the audioData
    audioBuffer = silentBuffer;
    audioBuffer.insert(audioBuffer.end(), audioData.begin(), audioData.end()); // Add the actual audio data after silence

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
    builder.setBufferCapacityInFrames(256); // Adjust buffer size here if necessary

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

        vibrationController.vibrate(50);  // Vibrate for 50 milliseconds
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        isVibrationCompleted = true;  // Mark vibration as completed
    }

    checkForCompletion();  // Ensure both vibration and sound are done
}




void WavAudioPlayer::checkForCompletion() {
    if (isSoundCompleted && isVibrationCompleted) {
        LOGI("Both sound and vibration completed, stopping...");
        stopStream(); // Stop the player after both tasks have completed
    }
}

oboe::DataCallbackResult WavAudioPlayer::onAudioReady(oboe::AudioStream* oboeStream, void* audioData, int32_t numFrames) {
    auto* outputData = static_cast<int16_t*>(audioData);
    int32_t framesLeft = numFrames;

    if (bufferIndex >= (audioBuffer.size() / header.numChannels)) {
        bufferIndex = 11;  // Reset bufferIndex if we've reached the end
    }

    while (framesLeft > 0) {
        int32_t framesToWrite = std::min<int32_t>(framesLeft, (audioBuffer.size() / header.numChannels) - bufferIndex);

        int16_t* inputBuffer = audioBuffer.data() + bufferIndex * header.numChannels;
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
        bufferIndex = 11; // Reset buffer index if needed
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