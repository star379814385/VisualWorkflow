#include "WorkflowBuilder.h"
#include "WorkflowParam.h"
#include "../utils/base64.h"
#include <chrono>
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace CGraph;

WorkflowBuilder::WorkflowBuilder() = default;

WorkflowBuilder::~WorkflowBuilder() = default;

WorkflowResult WorkflowBuilder::execute(const json& workflow) {
    WorkflowResult result;
    result.success = false;

    if (!workflow.contains("nodes") || !workflow.contains("edges")) {
        result.error_message = "Invalid workflow: missing 'nodes' or 'edges' field";
        return result;
    }

    const auto& nodesJson = workflow["nodes"];
    const auto& edgesJson = workflow["edges"];

    if (nodesJson.empty()) {
        result.error_message = "Workflow has no nodes";
        return result;
    }

    GPipelinePtr pipeline = GPipelineFactory::create();
    CStatus status;

    std::unordered_map<std::string, WorkflowNodeBasePtr> nodeMap;
    std::unordered_map<std::string, GElementPtr> elementMap;

    // 第一步：创建并注册所有节点
    for (size_t i = 0; i < nodesJson.size(); i++) {
        const auto& nodeJson = nodesJson[i];
        std::string nodeId = nodeJson["id"].get<std::string>();
        std::string nodeType = nodeJson["type"].get<std::string>();

        WorkflowNodeBasePtr workflowNode = NodeRegistry::instance().createNode(nodeType);
        if (!workflowNode) {
            result.error_message = "Unknown node type: " + nodeType;
            GPipelineFactory::remove(pipeline);
            return result;
        }

        workflowNode->setNodeId(nodeId);

        if (nodeJson.contains("params")) {
            workflowNode->setParams(nodeJson["params"]);
        }

        // 注册节点到 pipeline
        GElementPtr element = workflowNode;
        status += pipeline->registerGNode(&element, {}, nodeId);
        if (!status.isOK()) {
            result.error_message = "Failed to register node " + nodeId + ": " + status.getInfo();
            GPipelineFactory::remove(pipeline);
            return result;
        }

        nodeMap[nodeId] = workflowNode;
        elementMap[nodeId] = element;

        // 为输出端口创建 param
        createOutputParams(pipeline, workflowNode);
    }

    // 第二步：建立依赖关系和端口映射
    for (size_t i = 0; i < edgesJson.size(); i++) {
        const auto& edgeJson = edgesJson[i];
        std::string sourceId = edgeJson["source"].get<std::string>();
        std::string sourceHandle = edgeJson["sourceHandle"].get<std::string>();
        std::string targetId = edgeJson["target"].get<std::string>();
        std::string targetHandle = edgeJson["targetHandle"].get<std::string>();

        // 添加依赖关系
        if (elementMap.count(sourceId) && elementMap.count(targetId)) {
            std::set<GElementPtr> depends;
            depends.insert(elementMap[sourceId]);
            CStatus depStatus = elementMap[targetId]->addDependGElements(depends);
            if (!depStatus.isOK()) {
                result.error_message = std::string("Failed to add dependency: ") + depStatus.getInfo();
                GPipelineFactory::remove(pipeline);
                return result;
            }
        }

        // 设置输入端口映射
        if (nodeMap.count(targetId)) {
            std::string paramKey = sourceId + "_" + sourceHandle;
            nodeMap[targetId]->setInputPortMapping(targetHandle, paramKey);
        }
    }

    // 第三步：初始化并执行
    status += pipeline->init();
    if (!status.isOK()) {
        result.error_message = "Pipeline init failed: " + status.getInfo();
        GPipelineFactory::remove(pipeline);
        return result;
    }

    // 为每个节点记录耗时：在执行前保存开始时间
    std::unordered_map<std::string, double> nodeStartTimes;
    for (const auto& pair : nodeMap) {
        nodeStartTimes[pair.first] = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    status += pipeline->run();
    if (!status.isOK()) {
        result.error_message = "Pipeline run failed: " + status.getInfo();
        pipeline->destroy();
        GPipelineFactory::remove(pipeline);
        return result;
    }

    // 记录执行结束时间，计算耗时
    double endTime = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    for (const auto& pair : nodeMap) {
        pair.second->setExecutionTimeMs(endTime - nodeStartTimes[pair.first]);
    }

    // 第四步：收集结果
    result.success = true;
    result.node_outputs = json::array();
    result.images = json::object();

    for (const auto& pair : nodeMap) {
        const std::string& nodeId = pair.first;
        WorkflowNodeBasePtr node = pair.second;

        json nodeOut = node->getOutputData();
        result.node_outputs.push_back(nodeOut);

        // 收集图像 base64
        auto outputPorts = node->getOutputPorts();
        for (const auto& port : outputPorts) {
            if (port.type == "image") {
                std::string paramKey = node->outputParamKey(port.name);
                ImageParam* imgParam = pipeline->getGParam<ImageParam>(paramKey);
                if (imgParam && !imgParam->image.empty()) {
                    std::string b64 = base64::encodeMat(imgParam->image, ".jpg");
                    result.images[nodeId + "_" + port.name] = b64;
                }
            }
        }
    }

    pipeline->destroy();
    GPipelineFactory::remove(pipeline);

    return result;
}

CStatus WorkflowBuilder::createOutputParams(GPipelinePtr pipeline, WorkflowNodeBasePtr node) {
    CStatus status;
    auto outputPorts = node->getOutputPorts();
    for (const auto& port : outputPorts) {
        std::string paramKey = node->outputParamKey(port.name);
        if (port.type == "image") {
            status += pipeline->createGParam<ImageParam>(paramKey);
        } else if (port.type == "scalar") {
            status += pipeline->createGParam<ScalarParam>(paramKey);
        } else if (port.type == "string") {
            status += pipeline->createGParam<StringParam>(paramKey);
        } else if (port.type == "dict") {
            status += pipeline->createGParam<DictParam>(paramKey);
        }
    }
    return status;
}
