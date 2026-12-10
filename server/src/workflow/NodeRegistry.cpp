#include "NodeRegistry.h"
#include "../nodes/LoadImageNode.h"
#include "../nodes/CalcAverageNode.h"
#include "../nodes/SaveImageNode.h"
#include "../nodes/FeatureCollectNode.h"
#include "../nodes/DrawFeaturesNode.h"

NodeRegistry& NodeRegistry::instance() {
    static NodeRegistry inst;
    return inst;
}

void NodeRegistry::registerNode(const std::string& typeName, NodeFactoryFunc factory) {
    factories_[typeName] = factory;
    type_names_.push_back(typeName);
}

WorkflowNodeBasePtr NodeRegistry::createNode(const std::string& typeName) {
    auto it = factories_.find(typeName);
    if (it != factories_.end()) {
        return it->second();
    }
    return nullptr;
}

json NodeRegistry::getAllNodeInfo() {
    json result = json::array();
    for (const auto& typeName : type_names_) {
        auto node = createNode(typeName);
        if (node) {
            json nodeInfo;
            nodeInfo["type"] = node->getTypeName();
            nodeInfo["displayName"] = node->getDisplayName();

            json inputs = json::array();
            for (const auto& port : node->getInputPorts()) {
                json p;
                p["name"] = port.name;
                p["type"] = port.type;
                p["label"] = port.label;
                inputs.push_back(p);
            }
            nodeInfo["inputs"] = inputs;

            json outputs = json::array();
            for (const auto& port : node->getOutputPorts()) {
                json p;
                p["name"] = port.name;
                p["type"] = port.type;
                p["label"] = port.label;
                outputs.push_back(p);
            }
            nodeInfo["outputs"] = outputs;

            json params = json::array();
            for (const auto& param : node->getParamDefs()) {
                json p;
                p["name"] = param.name;
                p["type"] = param.type;
                p["label"] = param.label;
                p["defaultValue"] = param.defaultValue;
                params.push_back(p);
            }
            nodeInfo["params"] = params;

            result.push_back(nodeInfo);
            delete node;
        }
    }
    return result;
}

bool NodeRegistry::hasNode(const std::string& typeName) {
    return factories_.find(typeName) != factories_.end();
}
