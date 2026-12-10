#ifndef UTILS_LOG_BUFFER_H
#define UTILS_LOG_BUFFER_H

#include <string>
#include <deque>
#include <mutex>

/**
 * @brief 线程安全环形日志缓冲
 *
 * 在 main() 启动时调用 startCapture() 将 stdout/stderr 重定向到本类，
 * 这样所有通过 std::cout / std::cerr 输出的日志（包括 WorkflowBuilder、
 * SaveImageNode 等打印的信息）都会被缓存，前端可通过 /api/logs 查询。
 *
 * 退出前调用 stopCapture() 会把缓存内容一次性刷回真实控制台，避免丢失。
 */
class LogBuffer {
public:
    static LogBuffer& instance() {
        static LogBuffer inst;
        return inst;
    }

    // 开始捕获 stdout/stderr 到内部缓冲
    void startCapture();
    // 停止捕获，把累积的日志刷回真实 stdout（程序退出前调用）
    void stopCapture();

    // 追加一行日志（外部直接调用，例如 httplib 的访问日志）
    void append(const std::string& line);

    // 返回最近 N 行日志（换行符分隔）
    std::string dump() const;

    // 追加日志的便捷重载
    void operator()(const std::string& line) { append(line); }

private:
    LogBuffer() = default;
    ~LogBuffer();
    LogBuffer(const LogBuffer&) = delete;
    LogBuffer& operator=(const LogBuffer&) = delete;

    mutable std::mutex mutex_;
    std::deque<std::string> lines_;
    static constexpr size_t kMaxLines = 500;
    bool capturing_ = false;
};

#endif // UTILS_LOG_BUFFER_H
