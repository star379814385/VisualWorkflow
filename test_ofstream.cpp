#include <iostream>
#include <fstream>
#include <string>

int main() {
    // Test 1: forward slash absolute path
    std::string path1 = "C:/Users/User/test_ofstream1.json";
    std::ofstream f1(path1);
    if (f1.is_open()) {
        f1 << "{\"test\": 1}" << std::endl;
        f1.close();
        std::cout << "Test 1 OK: " << path1 << std::endl;
    } else {
        std::cout << "Test 1 FAIL: " << path1 << std::endl;
    }

    // Test 2: backslash absolute path
    std::string path2 = "C:\\Users\\User\\test_ofstream2.json";
    std::ofstream f2(path2);
    if (f2.is_open()) {
        f2 << "{\"test\": 2}" << std::endl;
        f2.close();
        std::cout << "Test 2 OK: " << path2 << std::endl;
    } else {
        std::cout << "Test 2 FAIL: " << path2 << std::endl;
    }

    // Test 3: relative path
    std::string path3 = "test_ofstream3.json";
    std::ofstream f3(path3);
    if (f3.is_open()) {
        f3 << "{\"test\": 3}" << std::endl;
        f3.close();
        std::cout << "Test 3 OK: " << path3 << std::endl;
    } else {
        std::cout << "Test 3 FAIL: " << path3 << std::endl;
    }

    return 0;
}
