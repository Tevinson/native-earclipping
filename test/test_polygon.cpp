// 单元测试：polygon.hpp
#include "../src/alg/polygon.hpp"
#include "test.hpp"
// rmDuplicates：相邻重复、首尾重复、全重复
// ensureCCW：顺时针输入、逆时针输入
// isSimplePoly: 简单凸多边形、蝴蝶形、非相邻点/边触碰、共线重叠边
#include <iostream>
#include <string>
#include <vector>

// 误差
static const double eps = 1e-9;

int main() {
    TestStats stats;

    std::cout << "-------------------- signedPolyArea() --------------------"
              << std::endl;

    {
        // 逆时针正方形：面积应为 +1
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0, 1.0), Vec2(0.0, 1.0)};
        reportNear(stats, "逆时针正方形有向面积", 1.0, signedPolyArea(poly),
                   eps);
    }
    {
        // 顺时针正方形：面积应为 -1
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(0.0, 1.0),
                                  Vec2(1.0, 1.0), Vec2(1.0, 0.0)};
        reportNear(stats, "顺时针正方形有向面积", -1.0, signedPolyArea(poly),
                   eps);
    }
    {
        // 逆时针三角形：面积应为 +0.5
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(0.0, 1.0)};
        reportNear(stats, "逆时针三角形有向面积", 0.5, signedPolyArea(poly),
                   eps);
    }

    std::cout << "-------------------- ensureCCW() --------------------"
              << std::endl;

    {
        // 顺时针输入：应反转并返回 true
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(0.0, 1.0),
                                  Vec2(1.0, 1.0), Vec2(1.0, 0.0)};
        bool reversed = ensureCCW(poly, eps);
        reportBool(stats, "顺时针输入会反转", true, reversed);
        reportBool(stats, "反转后面积为正", true, signedPolyArea(poly) > 0.0);
    }
    {
        // 逆时针输入：不应反转并返回 false
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0, 1.0), Vec2(0.0, 1.0)};
        std::vector<Vec2> before = poly;
        bool reversed = ensureCCW(poly, eps);
        reportBool(stats, "逆时针输入不反转", false, reversed);
        reportBool(stats, "逆时针输入顺序不变", true,
                   vec2ListEqual(before, poly, eps));
    }

    std::cout << "-------------------- rmDuplicates() --------------------"
              << std::endl;

    {
        // 相邻重复 + 首尾重复
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0, 0.0), Vec2(2.0, 0.0),
                                  Vec2(0.0, 0.0)};
        rmDuplicates(poly, eps);
        std::vector<Vec2> expected = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                      Vec2(2.0, 0.0)};
        reportInt(stats, "去重后点数", expected.size(), poly.size());
        reportBool(stats, "去重后点序列一致", true,
                   vec2ListEqual(poly, expected, eps));
    }
    {
        // 全重复（全部点几乎相同）：最终应剩 1 个点
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(0.0, 0.0),
                                  Vec2(0.0, 0.0)};
        rmDuplicates(poly, eps);
        reportInt(stats, "全重复去重后点数", 1, poly.size());
    }
    {
        // 近似重复（部分相邻点几乎相同）
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0 + 5e-10, 0.0), Vec2(2.0, 0.0)};
        rmDuplicates(poly, eps);
        std::vector<Vec2> expected = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                      Vec2(2.0, 0.0)};
        reportBool(stats, "近似相邻重复点会被去掉", true,
                   vec2ListEqual(poly, expected, eps));
    }

    std::cout << "-------------------- isSimplePoly() --------------------"
              << std::endl;

    {
        // 简单凸多边形：true
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(2.0, 0.0),
                                  Vec2(2.0, 2.0), Vec2(0.0, 2.0)};
        reportBool(stats, "简单凸四边形", true, isSimplePoly(poly, eps));
    }
    {
        // 蝴蝶结（自交）：false
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(2.0, 2.0),
                                  Vec2(0.0, 2.0), Vec2(2.0, 0.0)};
        reportBool(stats, "蝴蝶结自交", false, isSimplePoly(poly, eps));
    }
    {
        // 非相邻点/边触碰（T 形碰撞）：false
        // E(1,0) 落在边 AB=(0,0)-(2,0) 上，但它并不是 AB 的端点
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(2.0, 0.0),
                                  Vec2(2.0, 2.0), Vec2(0.0, 2.0),
                                  Vec2(1.0, 0.0)};
        reportBool(stats, "T 形碰撞（端点落在非相邻边上）", false,
                   isSimplePoly(poly, eps));
    }
    {
        // 共线重叠边（非相邻边重叠）：false
        // 边 (0,0)-(4,0) 与边 (1,0)-(3,0) 共线且区间重叠
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(4.0, 0.0),
                                  Vec2(4.0, 2.0), Vec2(0.0, 2.0),
                                  Vec2(1.0, 0.0), Vec2(3.0, 0.0)};
        reportBool(stats, "共线重叠边", false, isSimplePoly(poly, eps));
    }

    std::cout << "TOTAL: pass=" << stats.pass << " fail=" << stats.fail << std::endl;
    return (stats.fail == 0) ? 0 : 1;
}