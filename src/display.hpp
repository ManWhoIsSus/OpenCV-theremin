#pragma once
#include <SDL.h>
#include <opencv2/core.hpp>
#include <memory>

class Display {
public:
    explicit Display(cv::Size size);
    ~Display();
    void show(const cv::Mat& frame);
    int wait(int milliseconds);
private:
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer{nullptr, SDL_DestroyRenderer};
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture{nullptr, SDL_DestroyTexture};
};
