#ifndef SAVE_IMAGE_NODE_H
#define SAVE_IMAGE_NODE_H

#include "../workflow/WorkflowNodeBase.h"

/**
 * @brief 图像保存节点
 *
 * 输入端口:
 *   - image: 图像数据 (cv::Mat)
 * 配置参数:
 *   - path: 保存路径 (string)
 * 输出端口:
 *   - result: 保存结果 (string)
 */
class SaveImageNode : public WorkflowNodeBase {
public:
    std::string getTypeName() const override { return "SaveImage"; }
    std::string getDisplayName() const override { return "存图"; }

    std::vector<PortDef> getInputPorts() const override {
        return {{"image", "image", "图像"}};
    }

    std::vector<PortDef> getOutputPorts() const override {
        return {{"result", "string", "保存结果"}};
    }

    std::vector<ParamDef> getParamDefs() const override {
        return {{"path", "string", "保存路径", "D:/output.jpg"}};
    }

    void setParams(const json& params) override;

    CStatus run() override;

    json getOutputData() override;

private:
    std::string save_path_;
};

#endif // SAVE_IMAGE_NODE_H
