#ifndef OpenCvCamera_H
#define OpenCvCamera_H

#include "ICamera.h"
#include <opencv2/opencv.hpp>
#include <memory>
#include <algorithm>
#include <cctype>

/**
 * @brief OpenCV 相机实现
 *
 * 支持 USB 相机、V4L2 设备（Linux）、macOS AVFoundation。
 * 通过 deviceId 或 index 打开相机。
 */
class OpencvCamera : public ICamera {
public:
    OpencvCamera(const std::string& deviceId, int index);
    ~OpencvCamera() override;

    bool open(const std::string& deviceId) override;
    bool read(cv::Mat& outMat) override;
    void close() override;
    bool isOpened() const override;
    std::string name() const override;
    json getMetadata() const override;

private:
    std::string device_id_;
    int index_;
    cv::VideoCapture cap_;
    bool opened_ = false;
};

#endif // OpenCvCamera_H
