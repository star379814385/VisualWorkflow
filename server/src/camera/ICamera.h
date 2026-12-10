#ifndef ICamera_H
#define ICamera_H

#include <string>
#include <memory>
#include <opencv2/opencv.hpp>
#include "../../third_party/json.hpp"

using json = nlohmann::json;

/**
 * @brief 相机抽象基类
 *
 * 后续可适配 Hikvision、Basler、FLIR 等工业相机，
 * 每种相机实现 ICamera 接口即可。
 */
class ICamera {
public:
    virtual ~ICamera() = default;

    /**
     * @brief 打开相机
     * @param deviceId 设备标识（OpenCV 为整数，V4L2 为路径，工业相机可为串号）
     * @return 是否成功
     */
    virtual bool open(const std::string& deviceId) = 0;

    /**
     * @brief 读取一帧
     * @param outMat 输出图像
     * @return 是否成功
     */
    virtual bool read(cv::Mat& outMat) = 0;

    /**
     * @brief 关闭相机
     */
    virtual void close() = 0;

    /**
     * @brief 相机是否已打开
     */
    virtual bool isOpened() const = 0;

    /**
     * @brief 相机名称（用于日志/前端显示）
     */
    virtual std::string name() const = 0;

    /**
     * @brief 获取相机元数据（分辨率、帧率等，可选）
     */
    virtual json getMetadata() const { return {}; }
};

using ICameraPtr = std::shared_ptr<ICamera>;

#endif // ICamera_H
