#include "audio.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr int sampleRate = 48000;
}

void Speaker::fill(std::int16_t* samples, int count, Voice target) {
    constexpr double turn = 6.283185307179586;
    for (int i = 0; i < count; ++i) {
        hz += 0.0015 * (target.hz - hz);
        level += 0.002 * (target.level - level);
        samples[i] = static_cast<std::int16_t>(12000 * level * std::sin(phase));
        phase += turn * hz / sampleRate;
        if (phase >= turn) phase -= turn;
    }
}

Speaker::Speaker() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) throw std::runtime_error(SDL_GetError());
    SDL_AudioSpec spec{};
    spec.freq = sampleRate;
    spec.format = AUDIO_S16SYS;
    spec.channels = 1;
    spec.samples = 512;
    spec.callback = callback;
    spec.userdata = this;
    device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (!device) {
        std::string error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        throw std::runtime_error("Opening audio output failed: " + error);
    }
    SDL_PauseAudioDevice(device, 0);
}

Speaker::~Speaker() {
    SDL_CloseAudioDevice(device);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void Speaker::set(Voice target) {
    SDL_LockAudioDevice(device);
    voice = target;
    remaining = sampleRate / 2;  // Fade out if the camera stops updating.
    SDL_UnlockAudioDevice(device);
}

void Speaker::callback(void* self, Uint8* stream, int bytes) {
    auto& s = *static_cast<Speaker*>(self);
    auto* out = reinterpret_cast<std::int16_t*>(stream);
    int count = bytes / sizeof(*out);
    int live = std::min(count, s.remaining);
    s.fill(out, live, s.voice);
    s.remaining -= live;
    s.fill(out+live, count-live, {s.voice.hz, 0});
}
