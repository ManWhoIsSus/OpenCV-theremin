#include "instrument.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
cv::Mat smooth(const cv::Mat& frame) {
    cv::Mat result;
    cv::GaussianBlur(frame, result, {5, 5}, 0);
    return result;
}

// The top few percent of the largest foreground object approximate the fingertips.
std::optional<cv::Point> fingertip(const cv::Mat& mask, cv::Rect zone) {
    cv::Mat labels, stats, centers;
    int count = cv::connectedComponentsWithStats(mask(zone), labels, stats, centers);
    int largest = 0;
    int area = std::max(12, zone.area() / 240);
    for (int i = 1; i < count; ++i) {
        int pixels = stats.at<int>(i, cv::CC_STAT_AREA);
        if (pixels >= area) {
            largest = i;
            area = pixels;
        }
    }
    if (!largest) return {};
    int seen = 0;
    for (int y = stats.at<int>(largest, cv::CC_STAT_TOP); y < labels.rows; ++y) {
        const auto* row = labels.ptr<int>(y);
        int hits = 0, sum = 0;
        for (int x = 0; x < labels.cols; ++x) {
            if (row[x] == largest) { sum += x; ++hits; }
        }
        seen += hits;
        if (hits && seen >= area * 0.04) return zone.tl() + cv::Point(sum / hits, y);
    }
    return {};
}

double height(cv::Point point, cv::Rect zone) {
    return std::clamp(1.0 - (point.y - zone.y) / double(zone.height - 1), 0.0, 1.0);
}

void hand(cv::Mat& frame, int x, int y) {
    cv::Scalar color(140, 178, 218);
    cv::rectangle(frame, {x-12,y+34}, {x+12,frame.rows-1}, color, cv::FILLED);
    cv::ellipse(frame, {x,y+32}, {20,22}, 0, 0, 360, color, cv::FILLED);
    for (int i = -1; i <= 2; ++i) {
        int dx = i*8-4;
        cv::line(frame, {x+dx,y+26}, {x+dx,y+3*std::abs(i)}, color, 7, cv::LINE_AA);
    }
}
}

void Instrument::calibrate(const cv::Mat& frame) {
    background = smooth(frame);
}

Voice Instrument::track(cv::Mat& frame, bool draw) {
    if (frame.size() != background.size() || frame.cols < 32 || frame.rows < 32)
        throw std::runtime_error("Input must have a consistent resolution of at least 32 x 32.");
    cv::Mat diff, mask;
    cv::absdiff(smooth(frame), background, diff);
    // Any sufficiently changed channel is foreground, including changes in hue.
    cv::inRange(diff, cv::Scalar::all(0), cv::Scalar::all(32), mask);
    cv::bitwise_not(mask, mask);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, cv::getStructuringElement(cv::MORPH_ELLIPSE,{3,3}));
    const int w = frame.cols, h = frame.rows;
    const cv::Rect pitchZone(w/20, h/8, w*3/8, h*3/4);
    const cv::Rect volumeZone(w-pitchZone.x-pitchZone.width, pitchZone.y, pitchZone.width, pitchZone.height);
    auto pitch = fingertip(mask, pitchZone);
    auto volume = fingertip(mask, volumeZone);
    Voice voice;
    if (pitch) voice.hz = 110.0 * std::exp2(3.0 * height(*pitch, pitchZone));
    if (volume && pitch) voice.level = height(*volume, volumeZone);
    if (draw) {
        auto overlay = [&](cv::Rect box, std::optional<cv::Point> point, const char* label, cv::Scalar color) {
            cv::rectangle(frame, box, color, 2);
            cv::putText(frame, label, {box.x, box.y-6}, cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1, cv::LINE_AA);
            if (point) cv::circle(frame, *point, 7, color, 2, cv::LINE_AA);
        };
        overlay(pitchZone, pitch, "PITCH", {120,230,195});
        overlay(volumeZone, volume, "VOLUME", {255,188,130});
        const auto status = pitch && volume ? cv::format("%.0f Hz   %.0f%%",voice.hz,100*voice.level) : cv::String("Muted - one hand per zone");
        cv::putText(frame, status, {w/20,h-h/24}, cv::FONT_HERSHEY_SIMPLEX, 0.6, {245,245,245}, 1, cv::LINE_AA);
    }
    return voice;
}

cv::Mat demoFrame(int index) {
    cv::Mat frame(360,640,CV_8UC3,cv::Scalar(48,40,32));
    const double t = index / double(demoFps);
    if (t >= 1 && t < 9) {
        hand(frame,150,cvRound(160 + 85*std::cos((t-1)*1.6)));
        hand(frame,485,cvRound(137 - 68*std::sin((t-1)*0.9)));
    }
    return frame;
}
