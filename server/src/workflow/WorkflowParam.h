#ifndef VISUAL_WORKFLOW_PARAM_H
#define VISUAL_WORKFLOW_PARAM_H

#include "CGraph.h"
#include <opencv2/opencv.hpp>
#include <string>
#include <map>
#include <utility>

/**
 * @brief 图像参数类型，用于在节点间传递 cv::Mat 数据
 */
struct ImageParam : public CGraph::GParam {
    CVoid reset(const CStatus& curStatus) override {
        (void)curStatus;
    }

    cv::Mat image;
};

/**
 * @brief 标量参数类型，用于传递像素均值等标量数据
 */
struct ScalarParam : public CGraph::GParam {
    CVoid reset(const CStatus& curStatus) override {
        (void)curStatus;
    }

    cv::Scalar value{0, 0, 0, 0};
};

/**
 * @brief 字符串参数类型，用于传递保存结果等字符串数据
 */
struct StringParam : public CGraph::GParam {
    CVoid reset(const CStatus& curStatus) override {
        (void)curStatus;
    }

    std::string value;
};

/**
 * @brief 特征值对：一个特征的名称与其数值
 */
struct FeatureValue {
    std::string name;
    double value{0.0};
};

/**
 * @brief 字典参数类型，用于传递「特征名 -> 特征值」映射
 *
 * 例如 CalcAverage 的平均值经 FeatureCollect 收集后，
 * 特征名为 "average"(B)，值为 111.24。
 */
struct DictParam : public CGraph::GParam {
    CVoid reset(const CStatus& curStatus) override {
        (void)curStatus;
    }

    // 特征名 -> 特征值（保持插入顺序）
    std::map<std::string, FeatureValue> value;
};

#endif // VISUAL_WORKFLOW_PARAM_H
