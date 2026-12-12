#include "audio.hpp"
#include "display.hpp"
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <charconv>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
constexpr char usage[] = "Usage: theremin [--camera N]\n";

void play(int cameraIndex) {
    cv::VideoCapture camera(cameraIndex);
    if (!camera.isOpened())
        throw std::runtime_error("Cannot open webcam " + std::to_string(cameraIndex));

    cv::Mat frame;
    if (!camera.read(frame) || frame.empty())
        throw std::runtime_error("No frames from webcam " + std::to_string(cameraIndex));

    const auto size = frame.size();
    Display display(size);
    Speaker speaker;
    Instrument instrument;
    using Clock = std::chrono::steady_clock;
    auto calibrationEnd = Clock::now() + std::chrono::seconds(2);

    do {
        if (frame.size() != size)
            throw std::runtime_error("Webcam resolution changed during capture.");
        cv::flip(frame, frame, 1);
        Voice voice;
        if (Clock::now() < calibrationEnd) {
            instrument.calibrate(frame);
            cv::putText(frame, "Calibrating - keep hands out of view", {10, 32},
                        cv::FONT_HERSHEY_SIMPLEX, 0.7, {80, 230, 255}, 2);
        } else {
            voice = instrument.track(frame);
        }
        speaker.set(voice);
        display.show(frame);
        switch (display.pollKey()) {
            case SDLK_ESCAPE:
            case SDLK_q: return;
            case SDLK_r: calibrationEnd = Clock::now() + std::chrono::seconds(2); break;
        }
    } while (camera.read(frame) && !frame.empty());
    throw std::runtime_error("Webcam stopped delivering frames.");
}
}

int main(int argc, char** argv) {
    int camera = 0;
    if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
        std::cout << usage;
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--camera") {
        std::string_view index(argv[2]);
        const char* end = index.data() + index.size();
        auto parsed = std::from_chars(index.data(), end, camera);
        if (parsed.ec != std::errc{} || parsed.ptr != end || camera < 0) {
            std::cerr << "Camera index must be a nonnegative integer.\n";
            return 1;
        }
    } else if (argc != 1) {
        std::cerr << usage;
        return 1;
    }

    try {
        play(camera);
    } catch (const std::exception& error) {
        std::cerr << "theremin: " << error.what() << '\n';
        return 1;
    }
}
