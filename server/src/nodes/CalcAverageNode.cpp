#include "CalcAverageNode.h"
#include "../workflow/NodeRegistry.h"
#include <opencv2/opencv.hpp>

REGISTER_WORKFLOW_NODE(CalcAverageNode, "CalcAverage");

void CalcAverageNode::setParams(const json& params) {
    if (params.contains("featureLabel")) {
        feature_label_ = params["featureLabel"].get<std::string>();
    }
}

CStatus CalcAverageNode::run() {
    cv::Mat img = readInputImage("image");
    if (img.empty()) {
        return CStatus("CalcAverageNode: input image is empty");
    }

    cv::Scalar meanVal = cv::mean(img);
    writeOutputScalar("average", meanVal);

    return CStatus();
}

json CalcAverageNode::getOutputData() {
    json result;
    result["nodeId"] = node_id_;
    result["type"] = getTypeName();
    result["executionTimeMs"] = execution_time_ms_;
    json avg;
    avg["type"] = "scalar";
    avg["featureLabel"] = feature_label_;
    avg["b"] = cached_scalar_[0];
    avg["g"] = cached_scalar_[1];
    avg["r"] = cached_scalar_[2];
    avg["a"] = cached_scalar_[3];
    result["outputs"]["average"] = avg;
    return result;
}
