#pragma once
#include "instrument.hpp"
#include <SDL.h>
#include <cstdint>

class Speaker {
public:
    Speaker();
    ~Speaker();
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;
    void set(Voice target);
private:
    static void callback(void* self, Uint8* stream, int bytes);
    void fill(std::int16_t* samples, int count, Voice target);
    double phase = 0, hz = 220, level = 0;
    Voice voice;
    int remaining = 0;
    SDL_AudioDeviceID device = 0;
};
