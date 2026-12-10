#ifndef CAMERA_FACTORY_H
#define CAMERA_FACTORY_H

#include "ICamera.h"
#include <string>
#include <memory>

/**
 * @brief 相机工厂
 *
 * 根据 type 创建对应的 ICamera 实现。
 * 后续新增工业相机时，只需在 create() 中添加 case 分支。
 */
class CameraFactory {
public:
    CameraFactory();
    ~CameraFactory();

    /**
     * @brief 创建相机
     * @param type     "opencv" | "file" | 后续可扩展 "hikvision" / "basler"
     * @param deviceId 设备标识（路径或相机串号）
     * @param index    备用索引（OpenCV 相机）
     */
    static ICameraPtr create(const std::string& type,
                             const std::string& deviceId,
                             int index);
};

#endif // CAMERA_FACTORY_H
