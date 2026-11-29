#include "audio.hpp"
#include "display.hpp"
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace fs = std::filesystem;
const char* usage = R"(theremin [--camera N | --video FILE | --demo] [--render OUTPUT.wav]
Default: mirrored webcam 0. Video files are shown in their recorded orientation.
Keep both zones clear during calibration. Raise the hand in the left zone for
higher pitch and the hand in the right zone for louder sound. R recalibrates the webcam;
Q or Esc exits. Rendering works with --demo or --video and needs no devices.
)";

int run(int argc, char** argv) {
    int camera = 0;
    bool demo = false, selected = false;
    std::string video, output;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { std::cout << usage; return 0; }
        if (arg == "--render" && i+1 < argc && output.empty()) { output = argv[++i]; continue; }
        if (selected) throw std::runtime_error("Choose one input source. See --help.");
        selected = true;
        if (arg == "--demo") demo = true;
        else if (arg == "--video" && i+1 < argc) video = argv[++i];
        else if (arg == "--camera" && i+1 < argc) {
            std::string index = argv[++i];
            if (index.find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("Camera index must be a nonnegative integer.");
            camera = std::stoi(index);
        } else throw std::runtime_error("Invalid option or missing value. See --help.");
    }
    const bool live = !demo && video.empty();
    if (live && !output.empty()) throw std::runtime_error("Render from --demo or --video.");
    if (!output.empty() && fs::exists(output)) throw std::runtime_error("Output already exists: " + output);

    cv::VideoCapture cap;
    double fps = demoFps;
    if (!demo) {
        bool opened = live ? cap.open(camera) : cap.open(video);
        if (!opened) throw std::runtime_error("Cannot open input. Try --demo for camera-free playback.");
        if (!live) {
            fps = cap.get(cv::CAP_PROP_FPS);
            if (!std::isfinite(fps) || fps < 0.1 || fps > 1000)
                throw std::runtime_error("Video needs a valid frame rate from 0.1 to 1000 fps.");
        }
    }
    Instrument instrument;
    std::unique_ptr<Speaker> speaker;
    std::unique_ptr<Display> display;
    std::unique_ptr<WaveFile> wave;
    cv::Mat frame;
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto calibrationEnd = start;
    int64_t totalSamples = 0, index = 0;
    for (;; ++index) {
        if (demo) {
            if (index == demoFrames) break;
            frame = demoFrame(static_cast<int>(index));
        } else if (!cap.read(frame) || frame.empty()) {
            if (live || !index) throw std::runtime_error("Input stopped delivering frames.");
            break;
        }
        if (live) cv::flip(frame, frame, 1);
        if (!index) {
            if (output.empty()) {
                speaker = std::make_unique<Speaker>();
                display = std::make_unique<Display>(frame.size());
            } else wave = std::make_unique<WaveFile>(output);
            start = Clock::now();
            calibrationEnd = start + std::chrono::seconds(2);
            instrument.calibrate(frame);
        }
        Voice voice;
        if (live && Clock::now() < calibrationEnd) {
            instrument.calibrate(frame);
            cv::putText(frame,"Keep hands out of the playing zones", {10,32},cv::FONT_HERSHEY_SIMPLEX,0.7,{80,230,255},2);
        } else voice = instrument.track(frame, speaker != nullptr);
        if (wave) {
            auto end = std::llround((index+1)*sampleRate/fps);
            wave->append(voice, static_cast<int>(end-totalSamples));
            totalSamples = end;
        } else {
            speaker->set(voice, live ? sampleRate/2 : static_cast<int>(sampleRate*(0.5+1/fps)));
            display->show(frame);
            int delay = 1;
            if (!live) {
                double elapsed = std::chrono::duration<double>(Clock::now()-start).count();
                delay = std::max(1, static_cast<int>(1000*((index+1)/fps-elapsed)));
            }
            int key = display->wait(delay);
            if (key == 27 || key == 'q') break;
            if (live && (key == 'r' || key == 'R')) calibrationEnd = Clock::now()+std::chrono::seconds(2);
        }
    }
    if (wave) { wave->finish(); std::cout << index << " frames rendered to " << output << '\n'; }
    return 0;
}

int main(int argc, char** argv) {
    try { return run(argc, argv); }
    catch (const std::exception& error) { std::cerr << "theremin: " << error.what() << '\n'; return 1; }
}
