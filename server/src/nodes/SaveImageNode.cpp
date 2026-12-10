#include "SaveImageNode.h"
#include "../workflow/NodeRegistry.h"
#include <opencv2/opencv.hpp>

REGISTER_WORKFLOW_NODE(SaveImageNode, "SaveImage");

void SaveImageNode::setParams(const json& params) {
    if (params.contains("path")) {
        save_path_ = params["path"].get<std::string>();
    }
}

CStatus SaveImageNode::run() {
    cv::Mat img = readInputImage("image");
    if (img.empty()) {
        return CStatus("SaveImageNode: input image is empty");
    }

    bool success = cv::imwrite(save_path_, img);
    std::string resultStr = success ?
        "Saved to " + save_path_ :
        "Failed to save to " + save_path_;

    writeOutputString("result", resultStr);
    cached_image_ = img.clone();

    if (!success) {
        return CStatus("SaveImageNode: failed to save image to " + save_path_);
    }

    return CStatus();
}

json SaveImageNode::getOutputData() {
    json result;
    result["nodeId"] = node_id_;
    result["type"] = getTypeName();
    result["executionTimeMs"] = execution_time_ms_;
    result["outputs"]["result"] = {
        {"type", "string"},
        {"value", cached_string_}
    };
    result["outputs"]["image"] = {
        {"type", "image"},
        {"width", cached_image_.cols},
        {"height", cached_image_.rows},
        {"channels", cached_image_.channels()}
    };
    return result;
}
