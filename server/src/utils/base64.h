#ifndef BASE64_H
#define BASE64_H

#include <string>
#include <vector>
#include <opencv2/opencv.hpp>

namespace base64 {

/**
 * @brief 将二进制数据编码为 base64 字符串
 */
std::string encode(const unsigned char* data, size_t len);

/**
 * @brief 将 base64 字符串解码为二进制数据
 */
std::vector<unsigned char> decode(const std::string& encoded);

/**
 * @brief 将 cv::Mat 编码为 base64（PNG格式）
 */
std::string encodeMat(const cv::Mat& img, const std::string& ext = ".png");

} // namespace base64

#endif // BASE64_H
