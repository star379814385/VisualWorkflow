#include "CameraFactory.h"
#include "OpencvCamera.h"
#include "FileCamera.h"

CameraFactory::CameraFactory() = default;

CameraFactory::~CameraFactory() = default;

ICameraPtr CameraFactory::create(const std::string& type,
                                 const std::string& deviceId,
                                 int index) {
    if (type == "file") {
        return std::make_shared<FileCamera>(deviceId, index);
    }
    return std::make_shared<OpencvCamera>(deviceId, index);
}
