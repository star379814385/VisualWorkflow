#include "FeatureCollectNode.h"
#include "../workflow/NodeRegistry.h"
#include <opencv2/opencv.hpp>
#include <sstream>
#include <algorithm>

REGISTER_WORKFLOW_NODE(FeatureCollectNode, "FeatureCollect");

namespace {
// 按逗号切分字符串，去掉两端空白
std::vector<std::string> splitCsv(const std::string& s) {
    std::vector<std::string> out;
    std::string tmp = s;
    std::string token;
    std::istringstream iss(tmp);
    while (std::getline(iss, token, ',')) {
        // trim 首尾空白
        auto b = token.find_first_not_of(" \t");
        auto e = token.find_last_not_of(" \t");
        if (b == std::string::npos || e == std::string::npos) {
            out.push_back("");
        } else {
            out.push_back(token.substr(b, e - b + 1));
        }
    }
    return out;
}
} // namespace

std::vector<PortDef> FeatureCollectNode::getInputPorts() const {
    std::vector<PortDef> ports;
    ports.reserve(input_count_);
    for (int i = 0; i < input_count_; i++) {
        // 端口标签使用 featureLabels 的第 i 项（若提供），否则通用 feature_N
        std::string label;
        auto labels = splitCsv(feature_labels_);
        if (i < (int)labels.size() && !labels[i].empty()) {
            label = labels[i];
        } else {
            label = "feature_" + std::to_string(i);
        }
        ports.push_back({"feature_" + std::to_string(i), "scalar", label});
    }
    return ports;
}

std::vector<PortDef> FeatureCollectNode::getOutputPorts() const {
    return {{"features", "dict", "特征字典"}};
}

std::vector<ParamDef> FeatureCollectNode::getParamDefs() const {
    return {
        {"inputCount", "int", "输入数量", "3"},
        {"featureLabels", "string", "特征名列表(逗号分隔)", "average"}
    };
}

void FeatureCollectNode::setParams(const json& params) {
    if (params.contains("inputCount")) {
        int count = params["inputCount"].get<int>();
        if (count < 1) count = 1;
        if (count > 20) count = 20;
        input_count_ = count;
    }
    if (params.contains("featureLabels")) {
        feature_labels_ = params["featureLabels"].get<std::string>();
    }
}

CStatus FeatureCollectNode::run() {
    auto labels = splitCsv(feature_labels_);
    std::map<std::string, FeatureValue> features;

    for (int i = 0; i < input_count_; i++) {
        std::string portName = "feature_" + std::to_string(i);
        cv::Scalar val = readInputScalar(portName);
        // 特征标签：优先使用 featureLabels 的第 i 项，否则用通用 feature_N
        std::string label;
        if (i < (int)labels.size() && !labels[i].empty()) {
            label = labels[i];
        } else {
            label = "feature_" + std::to_string(i);
        }
        features[label] = FeatureValue{label, val[0]};
    }

    writeOutputDict("features", features);

    return CStatus();
}

json FeatureCollectNode::getOutputData() {
    json result;
    result["nodeId"] = node_id_;
    result["type"] = getTypeName();
    result["executionTimeMs"] = execution_time_ms_;

    json dataJson = json::array();
    for (const auto& pair : cached_dict_) {
        dataJson.push_back({{"name", pair.second.name}, {"value", pair.second.value}});
    }
    result["outputs"]["features"] = {
        {"type", "dict"},
        {"data", dataJson}
    };

    return result;
}
