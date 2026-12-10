#ifndef CALC_AVERAGE_NODE_H
#define CALC_AVERAGE_NODE_H

#include "../workflow/WorkflowNodeBase.h"

/**
 * @brief 计算图像平均值节点
 *
 * 输入端口:
 *   - image: 图像数据 (cv::Mat)
 * 输出端口:
 *   - average: 平均像素值 (cv::Scalar, BGR三通道均值)
 */
class CalcAverageNode : public WorkflowNodeBase {
public:
    std::string getTypeName() const override { return "CalcAverage"; }
    std::string getDisplayName() const override { return "计算图像平均值"; }

    std::vector<PortDef> getInputPorts() const override {
        return {{"image", "image", "图像"}};
    }

    std::vector<PortDef> getOutputPorts() const override {
        return {{"average", "scalar", "平均值"}};
    }

    std::vector<ParamDef> getParamDefs() const override {
        return {{"featureLabel", "string", "特征名", "average"}};
    }

    void setParams(const json& params) override;

    CStatus run() override;

    json getOutputData() override;

private:
    std::string feature_label_ = "average";
};

#endif // CALC_AVERAGE_NODE_H
