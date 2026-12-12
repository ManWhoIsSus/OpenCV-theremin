#pragma once
#include <opencv2/core.hpp>

struct Voice {
    double hz = 220.0;
    double level = 0.0;
};

class Instrument {
public:
    void calibrate(const cv::Mat& frame);
    Voice track(cv::Mat& frame);
private:
    cv::Mat background;
};
