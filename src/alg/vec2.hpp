#pragma once
// 二维平面上的点和向量定义和基础运算
#include <cmath>

// 二元数，用于统一表达点和向量
struct Vec2 {
    double x;
    double y;
    // 纯数值构造（得到点或向量）
    Vec2(double a = 0.0, double b = 0.0) : x(a), y(b) {}
    // 用两个点构造（通过起点和终点得到向量）
    Vec2(const Vec2& pStart, const Vec2& pEnd)
        : x(pEnd.x - pStart.x), y(pEnd.y - pStart.y) {}
};

// 点乘（内积）
inline double dot(const Vec2& v1, const Vec2& v2) {
    return v1.x * v2.x + v1.y * v2.y;
}
// 叉乘（外积）
inline double vCross(const Vec2& v1, const Vec2& v2) {
    return v1.x * v2.y - v1.y * v2.x;  // 二维向量的叉积是一个标量
}
// 叉乘（外积）
inline double pCross(const Vec2& pStart, const Vec2& pEndA, const Vec2& pEndB) {
    /*
     * @brief: 计算三个点的叉乘
     *
     * @param: pStart 向量起始点
     *         pEndA 第一个向量的终点
     *         pEndB 第二个向量的终点
     * @return: 向量 pStart->pEndA 叉乘 pStart->pEndB 的结果
     */
    Vec2 v1(pStart, pEndA);
    Vec2 v2(pStart, pEndB);
    return vCross(v1, v2);
}
// 浮点数比较
inline bool doubleIsEqual(double a, double b, double eps = 1e-9) {
    return std::abs(a - b) <= eps ? true : false;
}
// 二元数比较
inline bool vec2IsEqual(const Vec2& a, const Vec2& b, double eps = 1e-9) {
    return doubleIsEqual(a.x, b.x, eps) && doubleIsEqual(a.y, b.y, eps);
}
