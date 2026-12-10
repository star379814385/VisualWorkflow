#ifndef FileCamera_H
#define FileCamera_H

#include "ICamera.h"
#include <filesystem>
#include <algorithm>
#include <vector>
#include <string>

/**
 * @brief 文件"相机"实现
 *
 * 把图片目录当作"相机"，每次 read() 读下一张图片（轮询）。
 * 用于离线回放、批量测试场景。
 *
 * 配置:
 *   - deviceId: 图片目录路径
 *   - index:    起始图片索引（按文件名排序）
 */
class FileCamera : public ICamera {
public:
    FileCamera(const std::string& dirPath, int startIndex);
    ~FileCamera() override = default;

    bool open(const std::string& deviceId) override;
    bool read(cv::Mat& outMat) override;
    void close() override;
    bool isOpened() const override;
    std::string name() const override;
    json getMetadata() const override;

private:
    std::string dir_path_;
    int index_;
    std::vector<std::string> image_list_;
    size_t current_ = 0;
    bool opened_ = false;
};

#endif // FileCamera_H
