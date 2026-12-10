#ifndef DRAW_FEATURES_NODE_H
#define DRAW_FEATURES_NODE_H

#include "../workflow/WorkflowNodeBase.h"

/**
 * @brief 特征绘制节点
 *
 * 将特征字典的内容以文字形式绘制到图像左上角。
 *
 * 输入端口:
 *   - image: 底图 (image)
 *   - features: 特征字典 (dict)
 * 输出端口:
 *   - image: 绘制后的图像 (image)
 * 配置参数:
 *   - fontScale: 字体缩放 (double, 默认 0.5, 范围 0.2-3.0)
 *   - color: 绘制颜色 (string, 默认 "0,0,255" 即蓝色，格式 "B,G,R")
 *   - thickness: 线宽 (int, 默认 2)
 */
class DrawFeaturesNode : public WorkflowNodeBase {
public:
    std::string getTypeName() const override { return "DrawFeatures"; }
    std::string getDisplayName() const override { return "特征绘制"; }

    std::vector<PortDef> getInputPorts() const override {
        return {
            {"image", "image", "图像"},
            {"features", "dict", "特征字典"}
        };
    }

    std::vector<PortDef> getOutputPorts() const override {
        return {{"image", "image", "绘制后图像"}};
    }

    std::vector<ParamDef> getParamDefs() const override {
        return {
            {"fontScale", "float", "字体缩放", "0.5"},
            {"color", "string", "绘制颜色(B,G,R)", "0,0,255"},
            {"thickness", "int", "线宽", "2"}
        };
    }

    void setParams(const json& params) override;

    CStatus run() override;

    json getOutputData() override;

private:
    double font_scale_ = 0.5;
    cv::Scalar color_ = cv::Scalar(0, 0, 255);  // BGR: blue
    int thickness_ = 2;
};

#endif // DRAW_FEATURES_NODE_H
