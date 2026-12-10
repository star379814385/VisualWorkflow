#ifndef LOAD_IMAGE_NODE_H
#define LOAD_IMAGE_NODE_H

#include "../workflow/WorkflowNodeBase.h"
#include "../camera/ICamera.h"

/**
 * @brief OpenCV 取图节点
 *
 * 支持多种取图模式（由 source 参数决定）：
 *   - "directory": 遍历指定目录中的图片（按文件名排序取第一张）
 *   - "camera":    读取相机摄取的图像帧（OpenCV 相机，V4L2/USB/AVFoundation）
 *   - "file":      文件相机，把图片目录当作"相机"轮询读帧
 *
 * 配置参数:
 *   - source:      取图来源，"directory" | "camera" | "file"，默认 "directory"
 *   - path:        图片目录路径（source=directory 或 source=file 时有效）
 *   - index:       相机编号 / 文件起始索引（默认 0）
 *   - listDir:     是否列出目录中的图片（source=directory 时有效，默认 false）
 *
 * 输出端口:
 *   - image: 图像数据 (cv::Mat)
 */
class LoadImageNode : public WorkflowNodeBase {
public:
    std::string getTypeName() const override { return "LoadImage"; }
    std::string getDisplayName() const override { return "OpenCV取图"; }

    std::vector<PortDef> getInputPorts() const override {
        return {};
    }

    std::vector<PortDef> getOutputPorts() const override {
        return {{"image", "image", "图像"}};
    }

    std::vector<ParamDef> getParamDefs() const override {
        return {
            {"source", "string", "来源(directory/camera/file)", "directory"},
            {"path", "string", "图片目录", ""},
            {"index", "int", "相机id/起始索引", "0"},
            {"listDir", "bool", "列出目录图片", "false"}
        };
    }

    void setParams(const json& params) override;

    CStatus run() override;

    json getOutputData() override;

private:
    std::string source_ = "directory";   // "directory" | "camera" | "file"
    std::string dir_path_;
    int camera_index_ = 0;
    bool list_dir_ = false;

    std::shared_ptr<ICamera> camera_;
};

#endif // LOAD_IMAGE_NODE_H
