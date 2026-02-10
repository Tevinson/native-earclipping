// 几何基础函数实现
#include "geometry.hpp"
#include <cmath>
#include <vector>

int orient(const Vec2& pA, const Vec2& pB, const Vec2& pC, double eps) {
    /*
     * @brief: 判断输入的三个点的空间顺序
     * @method: 利用叉积的性质，二维叉积结果为正则逆时针，为负为顺时针，为 0
     * 则共线
     *
     * @param: A, B, C 三个点
     * @return +1: A->B->C 为逆时针方向（凸）
     *         -1: A->B->C 为顺时针方向（凹）
     *          0: A, B, C 三点共线
     */

    double res = pCross(pA, pB, pC);
    if (doubleIsEqual(res, 0.0, eps))
        return 0;
    else if (res > 0.0)
        return 1;
    else
        return -1;
}

bool segIsStrictIntersect(const Vec2& pA,
                          const Vec2& pB,
                          const Vec2& pC,
                          const Vec2& pD,
                          double eps) {
    /*
     * @brief: 判断线段 AB 和 CD 是否严格相交（交于线段内部，不含端点）
     * @method:
     * 相交线段的端点在另一线段的两端，由此可以利用三点顺序判断两条线段的相交
     *
     * @param: A, B, C, D 四个点
     *         eps 浮点数比较误差
     * @return: AB 与 CD 是否严格相交
     */

    // 判断点 A 和点 B 是否在 CD 两侧
    int a = orient(pC, pD, pA, eps);
    int b = orient(pC, pD, pB, eps);
    // 判断点 C 和点 D 是否在 AB 两侧
    int c = orient(pA, pB, pC, eps);
    int d = orient(pA, pB, pD, eps);
    if (a * b == -1 && c * d == -1)
        return true;
    else
        return false;
}

bool pointIsInTriangle(const Vec2& pP,
                       const Vec2& pA,
                       const Vec2& pB,
                       const Vec2& pC,
                       double eps) {
    /*
     * @brief: 判断点 P 是否在给定的三角形内
     * @method:
     * 假设三角形的三个顶点输入的顺序不确定，则考虑使用类似于判断线段相交的方法
     * 即判断点 P 是否都在三角形三条边的同侧（调用 orient()，三次结果应相同）
     * 特殊情况：检测出共线，则点 P
     * 在某条边或其延长线上，若为前者应视为在三角形内，避免退化
     *
     * @param: P 需要判断的点
     *         A, B, C 组成三角形的三个顶点
     *         eps 浮点数比较误差
     * @return: P 是否在三角形内
     */
    int o1 = orient(pA, pB, pP, eps);
    int o2 = orient(pB, pC, pP, eps);
    int o3 = orient(pC, pA, pP, eps);
    bool hasPos = o1 > 0 || o2 > 0 || o3 > 0;
    bool hasNeg = o1 < 0 || o2 < 0 || o3 < 0;
    // 当点严格异侧于三角形的三条边时，则点在外部，否则在内部
    if (hasPos && hasNeg) {
        return false;
    } else {
        return true;
    }
}

bool pointIsOnSegment(const Vec2& pP,
                      const Vec2& pA,
                      const Vec2& pB,
                      double eps) {
    /*
     * @brief: 判断点 P 是否在给定的线段上
     * @method: 先判断 P 是否与两个端点共线，再判断 P 是否在
     * 两个端点围成的包围盒里
     *
     * @param: P 需要判断的点
     *         A, B 组成线段的两个顶点
     *         eps 浮点数比较误差
     * @return: P 是否在线段上
     */
    if (orient(pA, pB, pP, eps) != 0) {
        return false;
    } else if (pP.x >= std::min(pA.x, pB.x) - eps &&
               pP.x <= std::max(pA.x, pB.x) + eps &&
               pP.y >= std::min(pA.y, pB.y) - eps &&
               pP.y <= std::max(pA.y, pB.y) + eps) {
        return true;
    } else {
        return false;
    }
}
