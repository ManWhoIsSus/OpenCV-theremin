#pragma once
#include <opencv2/core.hpp>
#include <optional>

struct Voice {
    double hz = 220.0;
    double level = 0.0;
};

class Instrument {
public:
    void calibrate(const cv::Mat& frame);
    Voice track(cv::Mat& frame, bool draw);
private:
    cv::Mat background;
};

cv::Mat demoFrame(int index);
constexpr int demoFps = 30;
constexpr int demoFrames = demoFps * 10;
