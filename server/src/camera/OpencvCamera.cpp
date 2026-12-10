#include "OpencvCamera.h"

#if defined(__linux__)
#include <filesystem>
#endif

OpencvCamera::OpencvCamera(const std::string& deviceId, int index)
    : device_id_(deviceId), index_(index) {
    opened_ = false;
}

OpencvCamera::~OpencvCamera() {
    close();
}

bool OpencvCamera::open(const std::string& deviceId) {
    device_id_ = deviceId;
    opened_ = false;
    cap_.release();

#if defined(__linux__)
    // Linux: 优先 V4L2 路径，回退到数字索引
    if (!deviceId.empty()) {
        std::string path = deviceId;
        bool allDigits = !path.empty() &&
            std::all_of(path.begin(), path.end(), [](unsigned char c) { return std::isdigit(c); });
        if (allDigits) {
            path = "/dev/video" + path;
        }
        cap_.open(path, cv::CAP_V4L2);
        opened_ = cap_.isOpened();
    }
    if (!opened_) {
        cap_.release();
        cap_.open(index_, cv::CAP_V4L2);
        opened_ = cap_.isOpened();
    }
#else
    // Windows / macOS: 直接用 VideoCapture(index)
    if (!deviceId.empty()) {
        cap_.open(deviceId);
        opened_ = cap_.isOpened();
    } else {
        cap_.open(index_);
        opened_ = cap_.isOpened();
    }
#endif

    return opened_;
}

bool OpencvCamera::read(cv::Mat& outMat) {
    if (!cap_.isOpened()) return false;
    return cap_.read(outMat) && !outMat.empty();
}

void OpencvCamera::close() {
    cap_.release();
    opened_ = false;
}

bool OpencvCamera::isOpened() const {
    return opened_ && cap_.isOpened();
}

std::string OpencvCamera::name() const {
    return "OpenCV Camera";
}

json OpencvCamera::getMetadata() const {
    json m = json::object();
    m["type"] = "opencv";
    m["deviceId"] = device_id_;
    m["index"] = index_;
    if (cap_.isOpened()) {
        m["width"] = (int)cap_.get(cv::CAP_PROP_FRAME_WIDTH);
        m["height"] = (int)cap_.get(cv::CAP_PROP_FRAME_HEIGHT);
    }
    return m;
}
