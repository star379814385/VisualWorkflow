#include "WorkflowNodeBase.h"

cv::Mat WorkflowNodeBase::readInputImage(const std::string& portName) {
    auto it = input_port_mapping_.find(portName);
    if (it == input_port_mapping_.end()) {
        return cv::Mat();
    }
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(ImageParam, it->second.c_str())
    return param->image;
}

cv::Scalar WorkflowNodeBase::readInputScalar(const std::string& portName) {
    auto it = input_port_mapping_.find(portName);
    if (it == input_port_mapping_.end()) {
        return cv::Scalar(0, 0, 0, 0);
    }
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(ScalarParam, it->second.c_str())
    return param->value;
}

std::string WorkflowNodeBase::readInputString(const std::string& portName) {
    auto it = input_port_mapping_.find(portName);
    if (it == input_port_mapping_.end()) {
        return "";
    }
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(StringParam, it->second.c_str())
    return param->value;
}

std::map<std::string, FeatureValue> WorkflowNodeBase::readInputDict(const std::string& portName) {
    auto it = input_port_mapping_.find(portName);
    if (it == input_port_mapping_.end()) {
        return {};
    }
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(DictParam, it->second.c_str())
    return param->value;
}

void WorkflowNodeBase::writeOutputImage(const std::string& portName, const cv::Mat& image) {
    std::string key = outputParamKey(portName);
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(ImageParam, key.c_str())
    {
        CGRAPH_PARAM_WRITE_CODE_BLOCK(param)
        param->image = image.clone();
    }
    cached_image_ = image.clone();
}

void WorkflowNodeBase::writeOutputScalar(const std::string& portName, const cv::Scalar& value) {
    std::string key = outputParamKey(portName);
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(ScalarParam, key.c_str())
    {
        CGRAPH_PARAM_WRITE_CODE_BLOCK(param)
        param->value = value;
    }
    cached_scalar_ = value;
}

void WorkflowNodeBase::writeOutputString(const std::string& portName, const std::string& value) {
    std::string key = outputParamKey(portName);
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(StringParam, key.c_str())
    {
        CGRAPH_PARAM_WRITE_CODE_BLOCK(param)
        param->value = value;
    }
    cached_string_ = value;
}

void WorkflowNodeBase::writeOutputDict(const std::string& portName, const std::map<std::string, FeatureValue>& dict) {
    std::string key = outputParamKey(portName);
    auto* param = CGRAPH_GET_GPARAM_WITH_NO_EMPTY(DictParam, key.c_str())
    {
        CGRAPH_PARAM_WRITE_CODE_BLOCK(param)
        param->value = dict;
    }
    cached_dict_ = dict;
}
