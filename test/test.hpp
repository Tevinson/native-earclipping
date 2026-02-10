#pragma once
// 测试用数据结构和调试打印函数
#include <iostream>
#include <string>
#include <vector>
#include "../src/alg/vec2.hpp"

// 测试统计
struct TestStats {
    int pass = 0;
    int fail = 0;
};

// bool 型返回值调试打印
inline static void reportBool(TestStats& stats,
                              const std::string& name,
                              bool expected,
                              bool actual) {
    std::cout << "CASE " << name
              << ": expected=" << (expected ? "true" : "false")
              << " actual=" << (actual ? "true" : "false") << " "
              << ((expected == actual) ? "PASS" : "FAIL") << std::endl;
    if (expected == actual)
        stats.pass++;
    else
        stats.fail++;
}

// int 型返回值调试打印
inline static void reportInt(TestStats& stats,
                             const std::string& name,
                             int expected,
                             int actual) {
    std::cout << "CASE " << name << ": expected=" << expected
              << " actual=" << actual << " "
              << ((expected == actual) ? "PASS" : "FAIL") << std::endl;
    if (expected == actual)
        stats.pass++;
    else
        stats.fail++;
}

// Vec2 型返回值比较调试打印
inline static void reportNear(TestStats& stats,
                              const std::string& name,
                              double expected,
                              double actual,
                              double eps) {
    bool ok = doubleIsEqual(expected, actual, eps);
    std::cout << "CASE " << name << ": expected=" << expected
              << " actual=" << actual << " " << (ok ? "PASS" : "FAIL") << std::endl;
    if (ok)
        stats.pass++;
    else
        stats.fail++;
}

// Vec2 型返回值列表比较
inline static bool vec2ListEqual(const std::vector<Vec2>& a,
                                 const std::vector<Vec2>& b,
                                 double eps) {
    if (a.size() != b.size())
        return false;
    for (int i = 0; i < a.size(); i++) {
        if (!vec2IsEqual(a[i], b[i], eps))
            return false;
    }
    return true;
}

// int 型返回值列表比较
inline static bool intListEqual(const std::vector<int>& a,
                                const std::vector<int>& b) {
    if (a.size() != b.size())
        return false;
    for (int i = 0; i < a.size(); i++) {
        if (a[i] != b[i])
            return false;
    }
    return true;
}
