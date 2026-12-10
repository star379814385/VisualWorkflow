#ifndef FEATURE_COLLECT_NODE_H
#define FEATURE_COLLECT_NODE_H

#include "../workflow/WorkflowNodeBase.h"

/**
 * @brief 特征收集节点
 *
 * 将多个标量输入收集为一个特征字典输出。
 * 输入端口数量由 inputCount 参数动态决定（1-20）。
 *
 * 输入端口:
 *   - feature_0, feature_1, ..., feature_{n-1}: 标量值 (scalar)
 * 输出端口:
 *   - features: 特征字典 (dict)
 * 配置参数:
 *   - inputCount: 输入端口数量 (int, 默认 3, 范围 1-20)
 */
class FeatureCollectNode : public WorkflowNodeBase {
public:
    std::string getTypeName() const override { return "FeatureCollect"; }
    std::string getDisplayName() const override { return "特征收集"; }

    std::vector<PortDef> getInputPorts() const override;
    std::vector<PortDef> getOutputPorts() const override;
    std::vector<ParamDef> getParamDefs() const override;

    void setParams(const json& params) override;

    CStatus run() override;

    json getOutputData() override;

private:
    int input_count_ = 3;
    std::string feature_labels_ = "";
};

#endif // FEATURE_COLLECT_NODE_H
