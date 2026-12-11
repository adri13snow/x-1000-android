
#include "AudioEngine.h"
#include <android/log.h>
#include <cmath>

#define LOG_TAG "x1000-audio"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {
constexpr double kTwoPi = 6.28318530717958647692;
}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::start() {
    if (stream_ != nullptr) {
        return true;
    }

    AAudioStreamBuilder* builder = nullptr;
    aaudio_result_t result = AAudio_createStreamBuilder(&builder);
    if (result != AAUDIO_OK || builder == nullptr) {
        LOGE("No se pudo crear AAudioStreamBuilder: %s", AAudio_convertResultToText(result));
        return false;
    }

    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setSampleRate(builder, 48000);
    AAudioStreamBuilder_setDataCallback(builder, &AudioEngine::dataCallback, this);
    AAudioStreamBuilder_setErrorCallback(builder, &AudioEngine::errorCallback, this);

    result = AAudioStreamBuilder_openStream(builder, &stream_);
    AAudioStreamBuilder_delete(builder);

    if (result != AAUDIO_OK || stream_ == nullptr) {
        LOGE("Error abriendo stream AAudio: %s", AAudio_convertResultToText(result));
        stream_ = nullptr;
        return false;
    }

    sampleRate_ = AAudioStream_getSampleRate(stream_);
    channelCount_ = AAudioStream_getChannelCount(stream_);

    int32_t framesPerBurst = AAudioStream_getFramesPerBurst(stream_);
    AAudioStream_setBufferSizeInFrames(stream_, framesPerBurst * 2);

    result = AAudioStream_requestStart(stream_);
    if (result != AAUDIO_OK) {
        LOGE("Error iniciando stream AAudio: %s", AAudio_convertResultToText(result));
        stop();
        return false;
    }

    LOGI("AAudio iniciado: %d Hz, %d canales, burst=%d frames",
         sampleRate_, channelCount_, framesPerBurst);
    return true;
}

void AudioEngine::stop() {
    if (stream_ != nullptr) {
        AAudioStream_requestStop(stream_);
        AAudioStream_close(stream_);
        stream_ = nullptr;
        LOGI("AAudio detenido y liberado");
    }
}

aaudio_data_callback_result_t AudioEngine::dataCallback(
    AAudioStream* /*stream*/,
    void* userData,
    void* audioData,
    int32_t numFrames
) {
    auto* engine = static_cast<AudioEngine*>(userData);
    auto* output = static_cast<float*>(audioData);
    engine->renderAudio(output, numFrames);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void AudioEngine::errorCallback(
    AAudioStream* /*stream*/,
    void* userData,
    aaudio_result_t error
) {
    LOGE("AAudio errorCallback: %s", AAudio_convertResultToText(error));
    if (error == AAUDIO_ERROR_DISCONNECTED) {
        auto* engine = static_cast<AudioEngine*>(userData);
        engine->stop();
        engine->start();
    }
}

void AudioEngine::renderAudio(float* outputBuffer, int32_t numFrames) {
    const float gain = masterGain_.load(std::memory_order_relaxed);
    const float low = isoLow_.load(std::memory_order_relaxed);
    const float xPos = xPadX_.load(std::memory_order_relaxed);

    const double baseFreq = 110.0 + static_cast<double>(xPos) * 330.0;
    const double phaseIncrement = (kTwoPi * baseFreq) / static_cast<double>(sampleRate_);

    for (int32_t frame = 0; frame < numFrames; ++frame) {
        float sample = static_cast<float>(std::sin(phase_)) * gain * low;

        phase_ += phaseIncrement;
        if (phase_ >= kTwoPi) {
            phase_ -= kTwoPi;
        }

        outputBuffer[frame * 2] = sample;
        outputBuffer[frame * 2 + 1] = sample;
    }
}
