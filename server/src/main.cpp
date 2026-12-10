#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include "CGraph.h"
#include "../third_party/httplib.h"
#include "../third_party/json.hpp"
#include "workflow/NodeRegistry.h"
#include "workflow/WorkflowBuilder.h"
#include "utils/base64.h"
#include "utils/log_buffer.h"
#ifdef _WIN32
#include <windows.h>
#endif

using json = nlohmann::json;
using namespace httplib;

// 允许跨域
void addCorsHeaders(Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
}

namespace {

// 图片扩展名（小写）
bool isImageExt(const std::string& ext) {
    std::string e = ext;
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return std::tolower(c); });
    return e == ".jpg" || e == ".jpeg" || e == ".png" || e == ".bmp" ||
           e == ".tif" || e == ".tiff" || e == ".webp";
}

// 路径分隔符自动转换：Windows 下把 / 替换为 \，让 OpenCV/文件 API 能识别
std::string normalizePath(const std::string& p) {
    std::string out = p;
#if defined(_WIN32)
    for (auto& c : out) {
        if (c == '/') c = '\\';
    }
#endif
    return out;
}

// 遍历目录，返回按文件名排序后的图片路径列表
std::vector<std::string> listImagesInDir(const std::string& dir) {
    std::string normDir = normalizePath(dir);
    std::vector<std::string> result;
    std::error_code ec;
    if (!std::filesystem::exists(normDir, ec) || !std::filesystem::is_directory(normDir, ec)) {
        return result;
    }
    std::vector<std::string> names;
    for (const auto& entry : std::filesystem::directory_iterator(normDir, ec)) {
        std::string ext = entry.path().extension().string();
        if (isImageExt(ext)) {
            names.push_back(entry.path().filename().string());
        }
    }
    std::sort(names.begin(), names.end());
    for (const auto& n : names) {
        result.push_back((std::filesystem::path(normDir) / n).string());
    }
    return result;
}

// 相机模式打开逻辑（跨平台）
// Linux: 优先 /dev/videoN（V4L2 路径），OpenCV 数字索引在部分 distro 上不可靠
// Windows/macOS: 直接用 cv::VideoCapture(index)
bool openCamera(int index, cv::Mat& outMat, std::string& err) {
    cv::VideoCapture cap;
    bool opened = false;

#if defined(__linux__)
    std::string v4l2Path = "/dev/video" + std::to_string(index);
    cap.open(v4l2Path, cv::CAP_V4L2);
    opened = cap.isOpened();
    if (!opened) {
        cap.release();
        cap.open(index, cv::CAP_V4L2);
        opened = cap.isOpened();
    }
#else
    cap.open(index);
    opened = cap.isOpened();
#endif

    if (!opened) {
        cap.release();
        err = "failed to open camera " + std::to_string(index);
        return false;
    }
    if (!cap.read(outMat) || outMat.empty()) {
        cap.release();
        err = "failed to read frame from camera " + std::to_string(index);
        return false;
    }
    cap.release();
    return true;
}

// 根据 source 取图：
//   - "camera":    打开相机（跨平台，Linux 优先 V4L2 路径）
//   - "directory": 遍历目录取第一张排序后的图片（路径自动转换）
// 成功返回 true，否则返回 false 并填充 err。
bool acquireImage(const std::string& source,
                 const std::string& dirPath,
                 int cameraIndex,
                 cv::Mat& outMat,
                 std::string& err) {
    if (source == "camera") {
        return openCamera(cameraIndex, outMat, err);
    }
    auto images = listImagesInDir(dirPath);
    if (images.empty()) {
        err = "no images found in directory " + dirPath;
        return false;
    }
    outMat = cv::imread(normalizePath(images[0]));
    if (outMat.empty()) {
        err = "failed to read image " + images[0];
        return false;
    }
    return true;
}

} // namespace

// 把 LogBuffer 的原始字符串编码为 JSON 安全的 UTF-8 字符串
// （nlohmann 默认按 UTF-8 序列化，但 cout 重定向后字符可能丢失 BOM 信息）
std::string logToJsonSafe(std::string raw) {
    if (raw.empty()) {
        return "";
    }
    // 如果 raw 首字符是 UTF-8 中文首字节（0xE4-0xE9），则它本身已是 UTF-8
    // nlohmann::json 会按原字节序列输出，所以直接返回即可
    return raw;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    std::cout << "=== VisualWorkflow Server ===" << std::endl;

    // 开启日志捕获
    LogBuffer::instance().startCapture();

    // 确保节点注册表被初始化（触发静态注册）
    auto& registry = NodeRegistry::instance();
    json nodeInfo = registry.getAllNodeInfo();
    std::cout << "Registered nodes: " << nodeInfo.dump() << std::endl;
    LogBuffer::instance().append("Registered nodes: " + nodeInfo.dump());

    Server svr;

    // 处理 OPTIONS 预检请求
    svr.Options(".*", [](const Request& req, Response& res) {
        addCorsHeaders(res);
        res.status = 200;
    });

    // GET /api/nodes - 获取所有可用节点类型
    svr.Get("/api/nodes", [&](const Request& req, Response& res) {
        addCorsHeaders(res);
        json nodes = NodeRegistry::instance().getAllNodeInfo();
        json result;
        result["success"] = true;
        result["data"] = nodes;
        res.set_content(result.dump(), "application/json");
    });

    // POST /api/execute - 执行工作流
    svr.Post("/api/execute", [&](const Request& req, Response& res) {
        addCorsHeaders(res);
        try {
            json workflow = json::parse(req.body);
            std::cout << "Received workflow request with "
                      << workflow["nodes"].size() << " nodes, "
                      << workflow["edges"].size() << " edges" << std::endl;
            LogBuffer::instance().append("Received workflow request: " +
                std::to_string(workflow["nodes"].size()) + " nodes, " +
                std::to_string(workflow["edges"].size()) + " edges");

            WorkflowBuilder builder;
            WorkflowResult result = builder.execute(workflow);

            json response;
            response["success"] = result.success;
            if (result.success) {
                response["data"] = {
                    {"nodeOutputs", result.node_outputs},
                    {"images", result.images}
                };
                std::cout << "Workflow executed successfully" << std::endl;
                LogBuffer::instance().append("Workflow executed successfully");
            } else {
                response["error"] = result.error_message;
                std::cout << "Workflow failed: " << result.error_message << std::endl;
                LogBuffer::instance().append("Workflow failed: " + result.error_message);
            }
            res.set_content(response.dump(), "application/json");
        } catch (const std::exception& e) {
            json response;
            response["success"] = false;
            response["error"] = std::string("Exception: ") + e.what();
            res.set_content(response.dump(), "application/json");
            res.status = 500;
            std::cerr << "Exception: " << e.what() << std::endl;
        }
    });

    // GET /api/image - OpenCV 取图预览（目录首图 / 相机帧）
    svr.Get("/api/image", [&](const Request& req, Response& res) {
        addCorsHeaders(res);
        try {
            std::string source = req.has_param("source") ? req.get_param_value("source") : "directory";
            std::string dirPath = req.has_param("path") ? req.get_param_value("path") : "";
            std::string indexStr = req.has_param("index") ? req.get_param_value("index") : "0";
            int cameraIndex = 0;
            try { cameraIndex = std::stoi(indexStr); } catch (...) { cameraIndex = 0; }

            cv::Mat mat;
            std::string err;
            bool ok = acquireImage(source, dirPath, cameraIndex, mat, err);

            json response;
            if (!ok) {
                response["success"] = false;
                response["error"] = err;
                res.set_content(response.dump(), "application/json");
                res.status = 404;
                std::cout << "[image] " << err << std::endl;
                LogBuffer::instance().append("[image] " + err);
                return;
            }

            // 编码为 JPEG base64
            std::string b64;
            int width = 0, height = 0, channels = 0;
            std::vector<uchar> buf;
            bool encOk = cv::imencode(".jpg", mat, buf);
            if (encOk && !buf.empty()) {
                b64 = base64::encode(buf.data(), buf.size());
            }
            width = mat.cols;
            height = mat.rows;
            channels = mat.channels();

            response["success"] = true;
            response["data"] = {
                {"image", b64},
                {"width", width},
                {"height", height},
                {"channels", channels},
                {"source", source}
            };
            res.set_content(response.dump(), "application/json");
            std::cout << "[image] acquired " << (source == "camera" ? "camera" : "directory")
                      << " " << width << "x" << height << " (b64 len " << b64.size() << ")" << std::endl;
            LogBuffer::instance().append("[image] acquired " + std::string(source == "camera" ? "camera" : "directory") +
                " " + std::to_string(width) + "x" + std::to_string(height));
        } catch (const std::exception& e) {
            json response;
            response["success"] = false;
            response["error"] = std::string("Exception: ") + e.what();
            res.set_content(response.dump(), "application/json");
            res.status = 500;
        }
    });

    // GET /api/logs - 获取后端日志（环形缓冲）
    svr.Get("/api/logs", [](const Request& req, Response& res) {
        addCorsHeaders(res);
        json response;
        response["success"] = true;
        response["data"] = {{"log", logToJsonSafe(LogBuffer::instance().dump())}};
        res.set_content(response.dump(), "application/json");
    });

    // POST /api/workflow/save - 保存工作流到文件
    svr.Post("/api/workflow/save", [&](const Request& req, Response& res) {
        addCorsHeaders(res);
        try {
            json body = json::parse(req.body);
            std::string path = body["path"].get<std::string>();
            json workflow = body["workflow"];

            std::ofstream file(path);
            if (!file.is_open()) {
                json response;
                response["success"] = false;
                response["error"] = "Failed to open file for writing: " + path;
                res.set_content(response.dump(), "application/json");
                res.status = 500;
                return;
            }

            file << workflow.dump(2);
            file.close();

            json response;
            response["success"] = true;
            response["message"] = "Workflow saved to " + path;
            res.set_content(response.dump(), "application/json");
            std::cout << "Workflow saved to " << path << std::endl;
            LogBuffer::instance().append("Workflow saved to " + path);
        } catch (const std::exception& e) {
            json response;
            response["success"] = false;
            response["error"] = std::string("Exception: ") + e.what();
            res.set_content(response.dump(), "application/json");
            res.status = 500;
            std::cerr << "Save workflow exception: " << e.what() << std::endl;
        }
    });

    // POST /api/workflow/load - 从文件加载工作流
    svr.Post("/api/workflow/load", [&](const Request& req, Response& res) {
        addCorsHeaders(res);
        try {
            json body = json::parse(req.body);
            std::string path = body["path"].get<std::string>();

            std::ifstream file(path);
            if (!file.is_open()) {
                json response;
                response["success"] = false;
                response["error"] = "Failed to open file for reading: " + path;
                res.set_content(response.dump(), "application/json");
                res.status = 500;
                return;
            }

            json workflow;
            file >> workflow;
            file.close();

            json response;
            response["success"] = true;
            response["data"] = workflow;
            res.set_content(response.dump(), "application/json");
            std::cout << "Workflow loaded from " << path << std::endl;
            LogBuffer::instance().append("Workflow loaded from " + path);
        } catch (const std::exception& e) {
            json response;
            response["success"] = false;
            response["error"] = std::string("Exception: ") + e.what();
            res.set_content(response.dump(), "application/json");
            res.status = 500;
            std::cerr << "Load workflow exception: " << e.what() << std::endl;
        }
    });

    // 健康检查
    svr.Get("/api/health", [](const Request& req, Response& res) {
        addCorsHeaders(res);
        json result;
        result["success"] = true;
        result["message"] = "VisualWorkflow Server is running";
        res.set_content(result.dump(), "application/json");
    });

    int port = 8080;
    std::cout << "Server starting on port " << port << " ..." << std::endl;
    LogBuffer::instance().append("Server starting on port " + std::to_string(port));
    std::cout << "API Endpoints:" << std::endl;
    std::cout << "  GET  /api/nodes         - Get available node types" << std::endl;
    std::cout << "  POST /api/execute       - Execute workflow" << std::endl;
    std::cout << "  GET  /api/image         - OpenCV image preview (directory/camera)" << std::endl;
    std::cout << "  GET  /api/logs          - Backend log buffer" << std::endl;
    std::cout << "  POST /api/workflow/save - Save workflow to file" << std::endl;
    std::cout << "  POST /api/workflow/load - Load workflow from file" << std::endl;
    std::cout << "  GET  /api/health        - Health check" << std::endl;
    std::cout << "Press Ctrl+C to stop." << std::endl;

    svr.listen("0.0.0.0", port);

    // 程序退出前刷新日志缓冲，把捕获的 stdout/stderr 交还给真实控制台
    LogBuffer::instance().stopCapture();

    return 0;
}
