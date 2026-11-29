#include "audio.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

void Oscillator::fill(std::int16_t* samples, int count, Voice target) {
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

void Speaker::set(Voice target, int holdSamples) {
    SDL_LockAudioDevice(device);
    voice = target;
    remaining = holdSamples;
    SDL_UnlockAudioDevice(device);
}

void Speaker::callback(void* self, Uint8* stream, int bytes) {
    auto& s = *static_cast<Speaker*>(self);
    auto* out = reinterpret_cast<std::int16_t*>(stream);
    int count = bytes / sizeof(*out);
    int live = std::min(count, s.remaining);
    s.osc.fill(out, live, s.voice);
    s.remaining -= live;
    s.osc.fill(out+live, count-live, {s.voice.hz, 0});
}

WaveFile::WaveFile(const std::string& path) : file(path, std::ios::binary) {
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.write("RIFF",4); number(36,4); file.write("WAVEfmt ",8);
    number(16,4); number(1,2); number(1,2); number(sampleRate,4);
    number(sampleRate*2,4); number(2,2); number(16,2);
    file.write("data",4); number(0,4);
}

void WaveFile::number(std::uint32_t value, int bytes) {
    while (bytes--) { file.put(static_cast<char>(value & 255)); value >>= 8; }
}

void WaveFile::append(Voice voice, int samples) {
    if (2ull*samples + dataSize + 36 > UINT32_MAX) throw std::runtime_error("WAV exceeds RIFF size limit.");
    std::array<std::int16_t,4096> block;
    while (samples > 0) {
        int n = std::min(samples, static_cast<int>(block.size()));
        osc.fill(block.data(), n, voice);
        for (int i = 0; i < n; ++i) number(static_cast<std::uint16_t>(block[i]),2);
        dataSize += n * 2;
        samples -= n;
    }
}

void WaveFile::finish() {
    file.seekp(4); number(36+dataSize,4);
    file.seekp(40); number(dataSize,4);
    file.close();
}
