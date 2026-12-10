#ifndef WORKFLOW_BUILDER_H
#define WORKFLOW_BUILDER_H

#include "CGraph.h"
#include "NodeRegistry.h"
#include "../../third_party/json.hpp"
#include <string>
#include <unordered_map>
#include <vector>

using json = nlohmann::json;

/**
 * @brief 工作流执行结果
 */
struct WorkflowResult {
    bool success;
    std::string error_message;
    json node_outputs;
    json images;
};

/**
 * @brief 工作流构建器
 *
 * 根据前端发来的 JSON 工作流配置，动态构建 CGraph pipeline 并执行。
 */
class WorkflowBuilder {
public:
    WorkflowBuilder();
    ~WorkflowBuilder();

    /**
     * @brief 执行工作流
     * @param workflow 前端发来的工作流配置 JSON
     * @return 执行结果
     */
    WorkflowResult execute(const json& workflow);

private:
    /**
     * @brief 根据节点输出端口创建对应的 GParam
     */
    CStatus createOutputParams(CGraph::GPipelinePtr pipeline, WorkflowNodeBasePtr node);
};

#endif // WORKFLOW_BUILDER_H
