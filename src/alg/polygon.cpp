// 多边形工具函数实现
#include "polygon.hpp"
#include <algorithm>
#include "geometry.hpp"

double signedPolyArea(const std::vector<Vec2>& poly) {
    /*
     * @brief: 计算多边形的有向面积
     * @method: 假设数组 poly 是严格有序点集，
     * 转化为三角形有向面积和，固定起始点构建向量组，
     * 计算“相邻”向量构成的三角形有向面积，再求和
     *
     * @param: poly 多边形顶点集合
     * @return: 多边形的有向面积
     */
    double res = 0.0;
    for (int i = 1; i < static_cast<int>(poly.size()) - 1; i++) {
        res += pCross(poly[0], poly[i], poly[i + 1]);
    }

    return res / 2.0;
}

bool ensureCCW(std::vector<Vec2>& poly, double eps) {
    /*
     * @brief: 判断多边形顶点集合的顺序，并归一化为逆时针方向
     * @method: 根据有向面积 signedPolyArea 的正负判断
     *
     * @param: poly 多边形顶点集合
     * @return: 若顶点集方向为逆时针方向，返回 false
     *          若顶点集方向为顺时针方向，返回 true
     */
    double signedArea = signedPolyArea(poly);
    if (signedArea < 0.0 - eps) {
        std::reverse(poly.begin(), poly.end());
        return true;
    }
    return false;
}

void rmDuplicates(std::vector<Vec2>& poly, double eps) {
    /*
     * @brief: 对多边形顶点集做预处理，去掉相邻近似顶点和零长度边
     * @method:
     * 一般零长度边是由相邻近似顶点导致的，因此只需关注相邻顶点和首尾顶点即可
     *
     * @param: poly 多边形顶点集合
     *         eps 浮点数比较误差
     */
    // 最初顶点集就没有 2 个以上的顶点，则跳过本函数
    if (poly.size() < 2)
        return;
    // 处理相邻顶点
    int i = 0;
    while (i + 1 < poly.size()) {
        if (vec2IsEqual(poly[i], poly[i + 1], eps))
            poly.erase(poly.begin() + i + 1);
        else
            i++;
    }
    // 处理首尾顶点
    while (poly.size() >= 2 && vec2IsEqual(poly.front(), poly.back(), eps))
        poly.pop_back();
}

bool isSimplePoly(const std::vector<Vec2>& poly, double eps) {
    /*
     * @brief: 检测多边形是否是简单多边形
     * @method: 简单多边形——边界为一条不自交的闭合折线
     * 简单多边形例子：正 n 边形
     * 复杂多边形例子：蝴蝶结形
     * 数学判断：
     * - 多边形的任意两条边，仅相邻边会相交于二者共享的顶点
     * - 非相邻边之间不允许出现：严格相交、T形碰撞（一条边的端点在另一条边上）
     *   和共线重叠（两条边共线且投影区间有重叠）
     *
     * @param: poly 多边形顶点集合
     *         eps 浮点数比较误差
     * @return: poly 是否是简单多边形
     */
    // 如果多边形顶点集小于3，则无法构成多边形
    int size = poly.size();
    if (size < 3)
        return false;
    // 遍历边
    for (int i = 0; i < size; i++) {
        // 当前遍历的边 AB 为(i, (i + 1) % size)
        int A = i;
        int B = (i + 1) % size;
        for (int j = i + 1; j < size; j++) {
            // 当前遍历的边 CD 为(j, (j + 1) % size)
            int C = j;
            int D = (j + 1) % size;
            if (B == C || D == A)
                // 如果当前的 AB 和 CD 是相邻边，则跳过检查
                continue;
            else {
                if (segIsStrictIntersect(poly[A], poly[B], poly[C], poly[D],
                                         eps))
                    // 已保证 AB 和 CD 不相邻，若严格相交，则不是简单多边形
                    return false;
                else if (pointIsOnSegment(poly[C], poly[A], poly[B], eps) ||
                         pointIsOnSegment(poly[D], poly[A], poly[B], eps) ||
                         pointIsOnSegment(poly[A], poly[C], poly[D], eps) ||
                         pointIsOnSegment(poly[B], poly[C], poly[D], eps))
                    // 已保证 AB 和 CD 不相邻，若有T形相交，则不是简单多边形
                    return false;
            }
        }
    }
    return true;
}
