#ifndef NODE_REGISTRY_H
#define NODE_REGISTRY_H

#include "WorkflowNodeBase.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief 节点工厂函数类型
 */
using NodeFactoryFunc = std::function<WorkflowNodeBasePtr()>;

/**
 * @brief 节点注册表
 *
 * 使用工厂模式，通过类型名称动态创建节点实例。
 */
class NodeRegistry {
public:
    static NodeRegistry& instance();

    /**
     * @brief 注册节点类型
     */
    void registerNode(const std::string& typeName, NodeFactoryFunc factory);

    /**
     * @brief 创建节点实例
     */
    WorkflowNodeBasePtr createNode(const std::string& typeName);

    /**
     * @brief 获取所有已注册的节点类型信息（用于 /api/nodes 接口）
     */
    json getAllNodeInfo();

    /**
     * @brief 检查节点类型是否存在
     */
    bool hasNode(const std::string& typeName);

private:
    NodeRegistry() = default;
    std::unordered_map<std::string, NodeFactoryFunc> factories_;
    std::vector<std::string> type_names_;
};

/**
 * @brief 自动注册辅助类
 */
template<typename T>
class NodeRegistrar {
public:
    NodeRegistrar(const std::string& typeName) {
        NodeRegistry::instance().registerNode(typeName, []() -> WorkflowNodeBasePtr {
            return new T();
        });
    }
};

#define REGISTER_WORKFLOW_NODE(ClassName, TypeName) \
    static NodeRegistrar<ClassName> _registrar_##ClassName(TypeName)

#endif // NODE_REGISTRY_H
