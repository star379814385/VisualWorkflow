#include "DrawFeaturesNode.h"
#include "../workflow/NodeRegistry.h"
#include <opencv2/opencv.hpp>
#include <sstream>

REGISTER_WORKFLOW_NODE(DrawFeaturesNode, "DrawFeatures");

static cv::Scalar parseColor(const std::string& colorStr) {
    // 格式: "B,G,R"
    int b = 255, g = 0, r = 0;
    std::stringstream ss(colorStr);
    std::string token;
    int idx = 0;
    while (std::getline(ss, token, ',') && idx < 3) {
        int val = std::atoi(token.c_str());
        if (idx == 0) b = val;
        else if (idx == 1) g = val;
        else if (idx == 2) r = val;
        idx++;
    }
    return cv::Scalar(b, g, r);
}

void DrawFeaturesNode::setParams(const json& params) {
    if (params.contains("fontScale")) {
        double val = params["fontScale"].get<double>();
        if (val < 0.2) val = 0.2;
        if (val > 3.0) val = 3.0;
        font_scale_ = val;
    }
    if (params.contains("color")) {
        color_ = parseColor(params["color"].get<std::string>());
    }
    if (params.contains("thickness")) {
        int val = params["thickness"].get<int>();
        if (val < 1) val = 1;
        if (val > 10) val = 10;
        thickness_ = val;
    }
}

CStatus DrawFeaturesNode::run() {
    cv::Mat img = readInputImage("image");
    if (img.empty()) {
        return CStatus("DrawFeaturesNode: input image is empty");
    }

    auto features = readInputDict("features");

    // 克隆图像，避免修改原始数据
    cv::Mat result = img.clone();

    int y = 30;
    int lineHeight = static_cast<int>(30 * font_scale_);

    int face = cv::FONT_HERSHEY_SIMPLEX;

    for (const auto& pair : features) {
        // 显示特征名（如 "average"）而非通用 feature_0
        std::string text = pair.second.name + ": " + std::to_string(pair.second.value);
        cv::putText(result, text, cv::Point(10, y), face, font_scale_, color_, thickness_);
        y += lineHeight;
    }

    writeOutputImage("image", result);

    return CStatus();
}

json DrawFeaturesNode::getOutputData() {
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
    return result;
}
