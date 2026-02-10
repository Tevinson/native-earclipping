#pragma once
// 多边形工具函数声明
#include <vector>
#include "vec2.hpp"

// 计算多边形的有向面积
double signedPolyArea(const std::vector<Vec2>& poly);

// 判断多边形顶点集合的顺序，并归一化为逆时针方向
bool ensureCCW(std::vector<Vec2>& poly, double eps = 1e-9);

// 对多边形顶点集做预处理，去掉相邻近似顶点和零长度边
void rmDuplicates(std::vector<Vec2>& poly, double eps = 1e-9);

// 检测多边形是否是简单多边形
bool isSimplePoly(const std::vector<Vec2>& poly, double eps = 1e-9);
