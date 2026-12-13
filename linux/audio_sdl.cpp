// Linux: the mixer's output through an SDL3 audio stream (PipeWire, PulseAudio or ALSA, whichever SDL finds), in
// place of runtime/audio/xaudio2.cpp
#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

#include "app/app.h"
#include "audio/audio.h"
#include "core/log.h"

namespace audio {

uint32_t Channels() {
    static const uint32_t n = [] {
        uint32_t want = app::Get().speakers;  // 0 auto, 1 stereo, 2 5.1
        if (want == 2) {
            LOGR("audio: 5.1 surround (the Speakers setting)");
            return 6u;
        }
        if (want == 1) {
            LOGR("audio: stereo (the Speakers setting)");
            return 2u;
        }
        // auto: 5.1 when the default device has six channels or more
        uint32_t ch = 2;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            SDL_AudioSpec spec{};
            if (SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr) && spec.channels >= 6) ch = 6;
            LOGR("audio: the sound device has %d channels: %s (Speakers: auto)", spec.channels, ch == 6 ? "5.1 surround" : "stereo");
        }
        return ch;
    }();
    return n;
}

void StartOutput(std::function<void(float*, uint32_t)> render) {
    std::thread([render] {
        const uint32_t ch = Channels();
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            LOGE("audio: SDL has no sound (%s), no sound", SDL_GetError());
            return;
        }
        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_F32;
        spec.channels = int(ch);  // SDL's 5.1 order is FL FR FC LFE BL BR, the mixer's
        spec.freq = int(kRate);
        SDL_AudioStream* stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream) {
            LOGE("audio: no sound device (%s), no sound", SDL_GetError());
            return;
        }
        SDL_ResumeAudioStreamDevice(stream);
        LOGR("audio: output %u channels through SDL (%s)", ch, SDL_GetCurrentAudioDriver());
        constexpr uint32_t kFrames = kRate / 100;
        const int kBytes = int(kFrames * 4 * ch);
        int depth = 3;  // 10 ms buffers kept queued: one more each time the device runs dry, up to 100 ms
        std::vector<float> b(kFrames * ch);
        for (uint32_t n = 0;; n++) {
            int queued = SDL_GetAudioStreamQueued(stream);
            if (n && queued <= 0 && depth < 10) {
                depth++;
                LOGR("audio: output ran dry, queueing %d ms from now", depth * 10);
            }
            if (queued >= depth * kBytes) {
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }
            // paused (app::Held): the mixer takes no time, so the game's sounds wait where they were; muted, they
            // play on unheard
            if (app::Held()) std::fill(b.begin(), b.end(), 0.0f);
            else {
                render(b.data(), kFrames);
                if (app::Muted()) std::fill(b.begin(), b.end(), 0.0f);
            }
            if (!SDL_PutAudioStreamData(stream, b.data(), kBytes)) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }).detach();
}

}  // namespace audio
