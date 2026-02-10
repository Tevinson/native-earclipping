#pragma once
// EarClipping 算法核心声明
#include <array>
#include <vector>
#include "vec2.hpp"

// 主算法
std::vector<std::array<int, 3>> triangulate(const std::vector<Vec2>& input,
                                            double eps = 1e-9);

// 对带有索引表的多边形顶点集做预处理，去掉相邻近似顶点和零长度边
void rmDuplicatesWithIdx(std::vector<Vec2>& poly,
                         std::vector<int>& idx,
                         double eps = 1e-9);

// 判断给定的三角形是否构成“耳”
bool isEar(int piPrev,
           int piCurr,
           int piPost,
           const std::vector<Vec2>& poly,
           double eps = 1e-9);
