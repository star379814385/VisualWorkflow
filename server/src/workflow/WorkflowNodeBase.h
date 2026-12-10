#ifndef VISUAL_WORKFLOW_NODE_BASE_H
#define VISUAL_WORKFLOW_NODE_BASE_H

#include "CGraph.h"
#include "WorkflowParam.h"
#include "../../third_party/json.hpp"
#include <string>
#include <unordered_map>
#include <vector>

using json = nlohmann::json;

/**
 * @brief 端口定义
 */
struct PortDef {
    std::string name;
    std::string type;  // "image", "scalar", "string", "bool"
    std::string label; // 显示名称
};

/**
 * @brief 参数定义（配置参数）
 */
struct ParamDef {
    std::string name;
    std::string type;  // "string", "int", "float", "bool"
    std::string label; // 显示名称
    std::string defaultValue;
};

/**
 * @brief 工作流节点基类
 *
 * 所有可视化工作流节点都继承此类。
 * - 配置参数 (params)：由用户在前端配置，在执行前设置
 * - 输入端口 (inputPorts)：从其他节点的输出端口接收数据
 * - 输出端口 (outputPorts)：向其他节点传递数据
 *
 * 数据通过 CGraph 的 GParam 机制在 pipeline 层面传递。
 * 每个输出端口的数据存储在 pipeline param 中，key 为 "{nodeId}_{portName}"。
 */
class WorkflowNodeBase : public CGraph::GNode {
public:
    /**
     * @brief 设置节点ID
     */
    void setNodeId(const std::string& id) { node_id_ = id; }

    /**
     * @brief 获取节点ID
     */
    std::string getNodeId() const { return node_id_; }

    /**
     * @brief 设置配置参数（从JSON）
     */
    virtual void setParams(const json& params) = 0;

    /**
     * @brief 获取节点输出数据（用于返回给前端）
     */
    virtual json getOutputData() = 0;

    /**
     * @brief 设置输入端口映射（输入端口名 -> pipeline param key）
     */
    void setInputPortMapping(const std::string& portName, const std::string& paramKey) {
        input_port_mapping_[portName] = paramKey;
    }

    /**
     * @brief 获取输入端口定义
     */
    virtual std::vector<PortDef> getInputPorts() const = 0;

    /**
     * @brief 获取输出端口定义
     */
    virtual std::vector<PortDef> getOutputPorts() const = 0;

    /**
     * @brief 获取配置参数定义
     */
    virtual std::vector<ParamDef> getParamDefs() const = 0;

    /**
     * @brief 获取节点类型名称
     */
    virtual std::string getTypeName() const = 0;

    /**
     * @brief 获取节点显示名称
     */
    virtual std::string getDisplayName() const = 0;

protected:
    std::string node_id_;
    std::unordered_map<std::string, std::string> input_port_mapping_;
    /**
     * @brief 读取输入端口数据（从pipeline param中获取图像）
     */
    cv::Mat readInputImage(const std::string& portName);

    /**
     * @brief 读取输入端口数据（从pipeline param中获取标量）
     */
    cv::Scalar readInputScalar(const std::string& portName);

    /**
     * @brief 读取输入端口数据（从pipeline param中获取字符串）
     */
    std::string readInputString(const std::string& portName);

    /**
     * @brief 读取输入端口数据（从pipeline param中获取字典）
     */
    std::map<std::string, FeatureValue> readInputDict(const std::string& portName);

    /**
     * @brief 写入输出端口数据（图像）
     */
    void writeOutputImage(const std::string& portName, const cv::Mat& image);

    /**
     * @brief 写入输出端口数据（标量）
     */
    void writeOutputScalar(const std::string& portName, const cv::Scalar& value);

    /**
     * @brief 写入输出端口数据（字符串）
     */
    void writeOutputString(const std::string& portName, const std::string& value);

    /**
     * @brief 写入输出端口数据（字典）
     */
    void writeOutputDict(const std::string& portName, const std::map<std::string, FeatureValue>& dict);

    /**
     * @brief 生成输出端口的 param key
     */
    std::string outputParamKey(const std::string& portName) const {
        return node_id_ + "_" + portName;
    }

    // 使 WorkflowBuilder 成为友类，可访问 outputParamKey
    friend class WorkflowBuilder;

    /**
     * @brief 缓存输出数据（用于返回给前端）
     */
    cv::Mat cached_image_;
    cv::Scalar cached_scalar_{0, 0, 0, 0};
    std::string cached_string_;
    std::map<std::string, FeatureValue> cached_dict_;

    /**
     * @brief 节点执行耗时（毫秒），由 WorkflowBuilder 在 run() 前后自动记录
     */
    double execution_time_ms_ = 0.0;

public:
    double getExecutionTimeMs() const { return execution_time_ms_; }
    void setExecutionTimeMs(double ms) { execution_time_ms_ = ms; }
};

using WorkflowNodeBasePtr = WorkflowNodeBase*;

#endif // VISUAL_WORKFLOW_NODE_BASE_H
