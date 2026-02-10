// EarClipping 算法核心实现
#include "ear-clipping.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>
#include "geometry.hpp"
#include "polygon.hpp"
#include "vec2.hpp"

std::vector<std::array<int, 3>> triangulate(const std::vector<Vec2>& input,
                                            double eps) {
    /*
     * @brief: EarClipping 多边形三角化主算法
     * @method:
     * 1. 拷贝输入的顶点集并建立维护一个与原始输入对应的索引表
     * 2. 对顶点集进行预处理（rmDuplicates, poly.size() >=3, ensureCCW,
     * isSimplePoly）
     * 3. 线性遍历顶点集，判断当前顶点与相邻的两个顶点是否构成“耳”（isEar）
     * 4. 构成“耳”则从顶点集中剔除当前顶点，记录对应的三角形，然后继续遍历
     *    若始终没有找到“耳”，则认为多边形输入发生退化或有运算误差问题，提前退出
     * 5. 直到顶点集只剩下三个顶点，自动构成最后一个三角形
     * 6. 返回所有的三角形
     *
     * @param: input 输入的点集
     *         eps 浮点比较误差
     * @return: 三角形集合
     */
    // 1. 事前准备
    std::vector<std::array<int, 3>> triangles;
    std::vector<Vec2> poly = input;
    std::vector<int> idx;
    for (int i = 0; i < poly.size(); i++)
        idx.push_back(i);
    // 预处理
    rmDuplicatesWithIdx(poly, idx, eps);
    if (poly.size() < 3)
        throw std::invalid_argument("输入点集无法构成多边形：顶点数小于3");
    if (ensureCCW(poly, eps))
        std::reverse(idx.begin(), idx.end());
    if (!isSimplePoly(poly, eps))
        throw std::invalid_argument("输入点集无法构成简单多边形");
    if (poly.size() == 3) {
        std::array<int, 3> tri = {idx[0], idx[1], idx[2]};
        triangles.push_back(tri);
        return triangles;
    }
    // 遍历顶点集
    int curr = 0, timer = 0;
    while (poly.size() > 3 && timer < poly.size()) {
        int prev = (curr - 1 + static_cast<int>(poly.size())) %
                   static_cast<int>(poly.size());
        int post = (curr + 1) % poly.size();
        if (isEar(prev, curr, post, poly, eps)) {
            timer = 0;
            std::array<int, 3> triangle = {idx[prev], idx[curr], idx[post]};
            triangles.push_back(triangle);
            // erase 函数会改变 vector 对象的 size，谨防越界！
            poly.erase(poly.begin() + curr);
            idx.erase(idx.begin() + curr);
            // 删点后，curr 回到上一个顶点位置
            curr = (curr - 1 + static_cast<int>(poly.size())) %
                   static_cast<int>(poly.size());
        } else {
            timer++;
            curr = (curr + 1) % poly.size();
        }
    }
    if (timer == poly.size())
        throw std::runtime_error(
            "输入点集无法被完全三角化：剩余不可三角化顶点数 n=" +
            std::to_string(poly.size()));
    std::array<int, 3> last = {idx[0], idx[1], idx[2]};
    triangles.push_back(last);

    return triangles;
}

void rmDuplicatesWithIdx(std::vector<Vec2>& poly,
                         std::vector<int>& idx,
                         double eps) {
    /*
     * @brief: 对带有索引表的多边形顶点集做预处理，去掉相邻近似顶点和零长度边
     * @method:
     * 一般零长度边是由相邻近似顶点导致的，因此只需关注相邻顶点和首尾顶点即可
     *
     * @param: poly 多边形顶点集合
     *         idx 多边形顶点集合索引表
     *         eps 浮点数比较误差
     */
    // 最初顶点集就没有 2 个以上的顶点，则跳过本函数
    if (poly.size() < 2)
        return;
    // 处理相邻顶点
    int i = 0;
    // 注意 erase 会改变 vector 对象的 size，谨防越界！
    while (i + 1 < poly.size()) {
        if (vec2IsEqual(poly[i], poly[i + 1], eps)) {
            poly.erase(poly.begin() + i + 1);
            idx.erase(idx.begin() + i + 1);
        } else {
            i++;
        }
    }
    // 处理首尾顶点
    while (poly.size() >= 2 && vec2IsEqual(poly.front(), poly.back(), eps)) {
        poly.pop_back();
        idx.pop_back();
    }
}

bool isEar(int piPrev,
           int piCurr,
           int piPost,
           const std::vector<Vec2>& poly,
           double eps) {
    /*
     * @brief: 判断给定的三角形是否是“耳”
     * @method: 先判断顶点的凸性（叉乘是否为正）
     * 再遍历其他所有顶点，判断是否有顶点落在了三角形内
     * 然后检查对角线是否与所有其他的边严格相交
     *
     * @param: piPrev, piCurr, piPost 相邻有序的三个顶点索引
     *         poly 多边形顶点集
     *         eps 浮点数比较误差
     * @return: 是否为耳
     */
    // 判断凸性
    if (orient(poly[piPrev], poly[piCurr], poly[piPost], eps) != 1)
        return false;
    // 是否有其他顶点落入三角形内
    for (int i = 0; i < poly.size(); i++) {
        if (i == piPrev || i == piCurr || i == piPost)
            continue;
        if (pointIsInTriangle(poly[i], poly[piPrev], poly[piCurr], poly[piPost],
                              eps))
            return false;
    }
    // 对角线（piPrev-piPost）是否与多边形的其他边（除了以 piPrev 和 piPost
    // 为端点的四条边）严格相交
    for (int i = 0; i < poly.size(); i++) {
        int j = (i + 1) % poly.size();
        if (i == piPrev || j == piPrev || i == piPost || j == piPost)
            continue;
        if (segIsStrictIntersect(poly[piPrev], poly[piPost], poly[i], poly[j],
                                 eps))
            return false;
    }

    return true;
}
