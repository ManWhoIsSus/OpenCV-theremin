#pragma once
#include "instrument.hpp"
#include <SDL.h>
#include <cstdint>
#include <fstream>
#include <string>

constexpr int sampleRate = 48000;
class Oscillator {
public:
    void fill(std::int16_t* samples, int count, Voice target);
private:
    double phase = 0, hz = 220, level = 0;
};

class Speaker {
public:
    Speaker();
    ~Speaker();
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;
    void set(Voice target, int holdSamples);
private:
    static void callback(void* self, Uint8* stream, int bytes);
    Oscillator osc;
    Voice voice;
    int remaining = 0;
    SDL_AudioDeviceID device = 0;
};

class WaveFile {
public:
    explicit WaveFile(const std::string& path);
    void append(Voice voice, int samples);
    void finish();
private:
    void number(std::uint32_t value, int bytes);
    std::ofstream file;
    Oscillator osc;
    std::uint32_t dataSize = 0;
};
