//
// Created by MattFor on 31.03.2025.
//

#include <mutex>
#include <atomic>
#include <cmath>
#include <vector>
#include <numbers>
#include <algorithm>

#include "../include/sound.hpp"

#ifdef VISUAL_SORTER_WITH_AUDIO

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_audio.h>

namespace
{
    constexpr int   SAMPLE_RATE = 48000;
    constexpr float AMPLITUDE   = 0.16f;

    constexpr float MIN_FREQUENCY = 220.0f;
    constexpr float MAX_FREQUENCY = 1760.0f;

    constexpr int MIN_TONE_MS = 8;
    constexpr int MAX_TONE_MS = 45;

    constexpr int MAX_QUEUED_MS = 80;

    std::mutex       g_mutex;
    SDL_AudioStream* g_stream        = nullptr;
    bool             g_ownsSubsystem = false;

    std::atomic g_rangeMin{
        0.0f
    };
    std::atomic g_rangeMax{
        0.0f
    };

    std::vector<float> g_samples;

    float frequency_for(const float value)
    {
        const float lo = g_rangeMin.load(std::memory_order_relaxed);
        const float hi = g_rangeMax.load(std::memory_order_relaxed);

        float t = 0.5f;
        if (hi > lo)
        {
            t = std::clamp(( value - lo ) / ( hi - lo ), 0.0f, 1.0f);
        }

        return MIN_FREQUENCY * std::pow(MAX_FREQUENCY / MIN_FREQUENCY, t);
    }
}

bool audio_init()
{
    std::lock_guard lock(g_mutex);

    if (g_stream != nullptr)
    {
        return true;
    }

    if (!SDL_WasInit(SDL_INIT_AUDIO))
    {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            SDL_Log("Audio unavailable, continuing without sound: %s", SDL_GetError());
            return false;
        }

        g_ownsSubsystem = true;
    }

    SDL_AudioSpec spec{};
    spec.format   = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq     = SAMPLE_RATE;

    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (g_stream == nullptr)
    {
        SDL_Log("Could not open an audio device %s", SDL_GetError());

        if (g_ownsSubsystem)
        {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            g_ownsSubsystem = false;
        }

        return false;
    }

    SDL_ResumeAudioStreamDevice(g_stream);
    return true;
}

void audio_shutdown()
{
    std::lock_guard lock(g_mutex);

    if (g_stream != nullptr)
    {
        SDL_DestroyAudioStream(g_stream);
        g_stream = nullptr;
    }

    if (g_ownsSubsystem)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        g_ownsSubsystem = false;
    }

    g_samples.clear();
    g_samples.shrink_to_fit();
}

void playTone(const float value, const int duration_ms)
{
    if (duration_ms < 0)
    {
        return;
    }

    std::lock_guard lock(g_mutex);

    if (g_stream == nullptr)
    {
        return;
    }

    constexpr int maxQueuedBytes = MAX_QUEUED_MS * SAMPLE_RATE / 1000 * static_cast<int>(sizeof(float));
    if (SDL_GetAudioStreamQueued(g_stream) > maxQueuedBytes)
    {
        return;
    }

    const int   milliseconds = std::clamp(duration_ms, MIN_TONE_MS, MAX_TONE_MS);
    const int   sampleCount  = milliseconds * SAMPLE_RATE / 1000;
    const float frequency    = frequency_for(value);
    const float step         = 2.0f * std::numbers::pi_v<float> * frequency / SAMPLE_RATE;

    const int fade = std::max(1, sampleCount / 8);

    g_samples.resize(static_cast<size_t>(sampleCount));
    for (int i = 0; i < sampleCount; ++i)
    {
        float envelope = 1.0f;
        if (i < fade)
        {
            envelope = static_cast<float>(i) / static_cast<float>(fade);
        }
        else if (i >= sampleCount - fade)
        {
            envelope = static_cast<float>(sampleCount - i) / static_cast<float>(fade);
        }

        g_samples[static_cast<size_t>(i)] = AMPLITUDE * envelope * std::sin(step * static_cast<float>(i));
    }

    SDL_PutAudioStreamData(g_stream, g_samples.data(), sampleCount * static_cast<int>(sizeof(float)));
}

void audio_set_value_range(const float minimum, const float maximum)
{
    if (!( maximum > minimum ))
    {
        return;
    }

    g_rangeMin.store(minimum, std::memory_order_relaxed);
    g_rangeMax.store(maximum, std::memory_order_relaxed);
}

#else // VISUAL_SORTER_WITH_AUDIO

bool audio_init()
{
    return false;
}void  audio_shutdown()
{}void audio_set_value_range(float, float)
{}void playTone(float, int)
{}

#endif // VISUAL_SORTER_WITH_AUDIO

void playTone(const int value, const int duration_ms)
{
    playTone(static_cast<float>(value), duration_ms);
}
