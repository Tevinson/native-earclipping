#pragma once
// 几何基础函数声明
#include "vec2.hpp"

// 判断输入的三个点的空间顺序
int orient(const Vec2& pA, const Vec2& pB, const Vec2& pC, double eps = 1e-9);

// 判断线段 AB 和 CD 是否严格相交（交于线段内部，不含端点）
bool segIsStrictIntersect(const Vec2& pA,
                          const Vec2& pB,
                          const Vec2& pC,
                          const Vec2& pD,
                          double eps = 1e-9);

// 判断点 P 是否在给定的三角形内
bool pointIsInTriangle(const Vec2& pP,
                       const Vec2& pA,
                       const Vec2& pB,
                       const Vec2& pC,
                       double eps = 1e-9);

// 判断点 P 是否在给定的线段上
bool pointIsOnSegment(const Vec2& pP,
                      const Vec2& pA,
                      const Vec2& pB,
                      double eps = 1e-9);
