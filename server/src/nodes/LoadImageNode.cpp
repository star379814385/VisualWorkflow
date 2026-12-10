#include "LoadImageNode.h"
#include "../workflow/NodeRegistry.h"
#include "../camera/CameraFactory.h"
#include <opencv2/opencv.hpp>
#include <filesystem>
#include <algorithm>
#include <vector>

namespace fs = std::filesystem;

// Path separator auto-convert: on Windows replace slash with backslash
static std::string normalizePath(const std::string& p) {
    std::string out = p;
#if defined(_WIN32)
    for (auto& c : out) {
        if (c == '/') c = '\\';
    }
#endif
    return out;
}

REGISTER_WORKFLOW_NODE(LoadImageNode, "LoadImage");

// Image extensions
static bool isImageExt(const std::string& ext) {
    std::string e = ext;
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c){ return std::tolower(c); });
    return e == ".jpg" || e == ".jpeg" || e == ".png" ||
           e == ".bmp" || e == ".tif" || e == ".tiff" || e == ".webp";
}

// List image files in a directory, sorted by filename
static std::vector<std::string> listImagesInDir(const std::string& dir) {
    std::string normDir = normalizePath(dir);
    std::vector<std::string> result;
    std::error_code ec;
    if (!fs::exists(normDir, ec) || !fs::is_directory(normDir, ec)) {
        return result;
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
        result.push_back((fs::path(normDir) / n).string());
    }
    return result;
}

void LoadImageNode::setParams(const json& params) {
    if (params.contains("source")) {
        source_ = params["source"].get<std::string>();
    }
    if (params.contains("path")) {
        dir_path_ = params["path"].get<std::string>();
    }
    if (params.contains("index")) {
        camera_index_ = params["index"].get<int>();
    }
    if (params.contains("listDir")) {
        list_dir_ = params["listDir"].get<bool>();
    }
}

CStatus LoadImageNode::run() {
    cv::Mat img;

    if (source_ == "camera" || source_ == "file") {
        // Create camera via CameraFactory
        std::string camType = (source_ == "file") ? "file" : "opencv";
        camera_ = CameraFactory::create(camType, dir_path_, camera_index_);

        if (!camera_ || !camera_->open(dir_path_)) {
            return CStatus("LoadImageNode: failed to open " + camType +
                           " source '" + dir_path_ + "' (index " +
                           std::to_string(camera_index_) + ")");
        }

        if (!camera_->read(img) || img.empty()) {
            camera_->close();
            return CStatus("LoadImageNode: failed to read frame from " + camType +
                           " source '" + dir_path_ + "'");
        }

        camera_->close();
    } else {
        // directory mode: read the first sorted image
        auto images = listImagesInDir(dir_path_);
        if (images.empty()) {
            return CStatus("LoadImageNode: no images found in directory " + dir_path_);
        }
        img = cv::imread(normalizePath(images[0]));
        if (img.empty()) {
            return CStatus("LoadImageNode: failed to read image " + images[0]);
        }
    }

    writeOutputImage("image", img);
    return CStatus();
}

json LoadImageNode::getOutputData() {
    json result;
    result["nodeId"] = node_id_;
    result["type"] = getTypeName();
    result["executionTimeMs"] = execution_time_ms_;
    result["outputs"]["image"] = {
        {"type", "image"},
        {"width", cached_image_.cols},
        {"height", cached_image_.rows},
        {"channels", cached_image_.channels()}
    };

    if (source_ == "directory" && list_dir_) {
        auto images = listImagesInDir(dir_path_);
        json arr = json::array();
        for (const auto& p : images) {
            arr.push_back(fs::path(p).filename().string());
        }
        result["images"] = arr;
        result["dirCount"] = (int)images.size();
    }

    return result;
}
