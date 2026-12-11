#pragma once

#include <aaudio/AAudio.h>
#include <atomic>
#include <cstdint>

class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool start();
    void stop();

    void setMasterGain(float gain) {
        masterGain_.store(gain, std::memory_order_relaxed);
    }

    void setIsolatorLow(float low) {
        isoLow_.store(low, std::memory_order_relaxed);
    }

    void setXPadPosition(float x, float y, bool active) {
        xPadX_.store(x, std::memory_order_relaxed);
        xPadY_.store(y, std::memory_order_relaxed);
        xPadActive_.store(active, std::memory_order_relaxed);
    }

private:
    static aaudio_data_callback_result_t dataCallback(
        AAudioStream* stream,
        void* userData,
        void* audioData,
        int32_t numFrames
    );

    static void errorCallback(
        AAudioStream* stream,
        void* userData,
        aaudio_result_t error
    );

    void renderAudio(float* outputBuffer, int32_t numFrames);

    AAudioStream* stream_ = nullptr;
    int32_t sampleRate_ = 48000;
    int32_t channelCount_ = 2;
    double phase_ = 0.0;

    std::atomic<float> masterGain_{0.25f};
    std::atomic<float> isoLow_{1.0f};
    std::atomic<float> xPadX_{0.5f};
    std::atomic<float> xPadY_{0.5f};
    std::atomic<bool> xPadActive_{false};
};

