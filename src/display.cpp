#include "display.hpp"
#include <stdexcept>

Display::Display(cv::Size size) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) throw std::runtime_error(SDL_GetError());
    window.reset(SDL_CreateWindow("OpenCV Theremin", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  size.width, size.height, SDL_WINDOW_RESIZABLE));
    if (!window) throw std::runtime_error(SDL_GetError());
    renderer.reset(SDL_CreateRenderer(window.get(), -1, 0));
    if (!renderer || SDL_RenderSetLogicalSize(renderer.get(),size.width,size.height) < 0)
        throw std::runtime_error(SDL_GetError());
    texture.reset(SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_BGR24, SDL_TEXTUREACCESS_STREAMING,
                                    size.width, size.height));
    if (!texture) throw std::runtime_error(SDL_GetError());
}

Display::~Display() {
    texture.reset();
    renderer.reset();
    window.reset();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void Display::show(const cv::Mat& frame) {
    if (SDL_UpdateTexture(texture.get(),nullptr,frame.data,static_cast<int>(frame.step)) < 0 ||
        SDL_RenderClear(renderer.get()) < 0 ||
        SDL_RenderCopy(renderer.get(),texture.get(),nullptr,nullptr) < 0)
        throw std::runtime_error(SDL_GetError());
    SDL_RenderPresent(renderer.get());
}

int Display::wait(int milliseconds) {
    Uint64 end = SDL_GetPerformanceCounter() + milliseconds*SDL_GetPerformanceFrequency()/1000;
    SDL_Event event;
    while (SDL_WaitEventTimeout(&event,milliseconds)) {
        if (event.type == SDL_QUIT) return SDLK_ESCAPE;
        if (event.type == SDL_KEYDOWN) return event.key.keysym.sym;
        Uint64 now = SDL_GetPerformanceCounter();
        if (now >= end) break;
        milliseconds = static_cast<int>((end-now)*1000/SDL_GetPerformanceFrequency());
    }
    return 0;
}
