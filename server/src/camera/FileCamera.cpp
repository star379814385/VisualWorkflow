#include "FileCamera.h"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

// Image extensions
static bool isImageExt(const std::string& ext) {
    std::string e = ext;
    std::transform(e.begin(), e.end(), e.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return e == ".jpg" || e == ".jpeg" || e == ".png" ||
           e == ".bmp" || e == ".tif" || e == ".tiff" || e == ".webp";
}

// Path separator: on Windows replace slash with backslash
static std::string normalizePath(const std::string& p) {
    std::string out = p;
#if defined(_WIN32)
    for (auto& c : out) {
        if (c == '/') c = '\\';
    }
#endif
    return out;
}

FileCamera::FileCamera(const std::string& dirPath, int startIndex)
    : dir_path_(dirPath), index_(startIndex) {
    opened_ = false;
}

bool FileCamera::open(const std::string& deviceId) {
    dir_path_ = deviceId;
    opened_ = false;
    image_list_.clear();
    current_ = 0;

    std::string normDir = normalizePath(dir_path_);
    std::error_code ec;
    if (!fs::exists(normDir, ec) || !fs::is_directory(normDir, ec)) {
        return false;
    }

    std::vector<std::string> names;
    for (const auto& entry : fs::directory_iterator(normDir, ec)) {
        std::string ext = entry.path().extension().string();
        if (isImageExt(ext)) {
            names.push_back(entry.path().filename().string());
        }
    }
    std::sort(names.begin(), names.end());
    for (const auto& n : names) {
        image_list_.push_back((fs::path(normDir) / n).string());
    }

    if (image_list_.empty()) {
        return false;
    }

    if (index_ >= 0 && static_cast<size_t>(index_) < image_list_.size()) {
        current_ = static_cast<size_t>(index_);
    } else {
        current_ = 0;
    }

    opened_ = true;
    return true;
}

bool FileCamera::read(cv::Mat& outMat) {
    if (!opened_ || image_list_.empty()) return false;

    if (current_ >= image_list_.size()) {
        current_ = 0;
    }

    std::string normPath = normalizePath(image_list_[current_]);
    outMat = cv::imread(normPath);
    current_++;

    return !outMat.empty();
}

void FileCamera::close() {
    opened_ = false;
    image_list_.clear();
    current_ = 0;
}

bool FileCamera::isOpened() const {
    return opened_ && !image_list_.empty();
}

std::string FileCamera::name() const {
    return "File Camera (directory: " + dir_path_ + ")";
}

json FileCamera::getMetadata() const {
    json m = json::object();
    m["type"] = "file";
    m["directory"] = dir_path_;
    m["imageCount"] = (int)image_list_.size();
    m["startIndex"] = index_;
    if (!image_list_.empty()) {
        size_t cur = current_ % image_list_.size();
        m["current"] = cur;
        m["currentFile"] = fs::path(image_list_[cur]).filename().string();
    }
    return m;
}
