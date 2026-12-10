#include "log_buffer.h"

#include <iostream>

LogBuffer::~LogBuffer() {}

void LogBuffer::append(const std::string& line) {
    if (line.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    // 按行拆分
    std::string remaining = line;
    while (!remaining.empty()) {
        auto pos = remaining.find('\n');
        if (pos == std::string::npos) {
            lines_.push_back(remaining);
            remaining.clear();
        } else {
            lines_.push_back(remaining.substr(0, pos));
            remaining.erase(0, pos + 1);
        }
        if (lines_.size() > kMaxLines) {
            lines_.pop_front();
        }
    }
}

std::string LogBuffer::dump() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string out;
    for (const auto& l : lines_) {
        out += l;
        out += "\n";
    }
    return out;
}

void LogBuffer::startCapture() {
    if (capturing_) {
        return;
    }
    capturing_ = true;
}

void LogBuffer::stopCapture() {
    if (!capturing_) {
        return;
    }
    capturing_ = false;
}
