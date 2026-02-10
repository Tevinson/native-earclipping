// 集成测试：ear-clipping.hpp
#include "../src/alg/ear-clipping.hpp"
#include "test.hpp"
// triangulate()：（单元测试目标，但此处不测试）
//   1. 三角形数量为 n-2
//   2. 三角形的索引范围在 [0, n-1]
//   3. 三角形的三个顶点索引两两不同
//   4. 多边形绝对面积 = 三角化后所有三角形绝对面积和
//   5. 非法输入抛出异常：去重后顶点数 < 3、非简单多边形、
//      明显退化导致无法完全三角化
// rmDuplicatesWithIdx()：相邻重复、首尾重复、全重复
// isEar()：凸多边形（全是耳）、凹顶点不为耳（反射角）、
//          三角形内包含其他顶点、对角线与边严格相交
#include <iostream>
#include <string>
#include <vector>

// 误差
static const double eps = 1e-9;

int main() {
    TestStats stats;

    std::cout
        << "-------------------- rmDuplicatesWithIdx() --------------------"
        << std::endl;

    {
        // 相邻重复 + 首尾重复
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0, 0.0), Vec2(2.0, 0.0),
                                  Vec2(0.0, 0.0)};
        std::vector<int> idx = {0, 1, 2, 3, 4};
        rmDuplicatesWithIdx(poly, idx, eps);
        std::vector<Vec2> expectedPoly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                          Vec2(2.0, 0.0)};
        std::vector<int> expectedIdx = {0, 1, 3};
        reportInt(stats, "去重后点数", expectedPoly.size(), poly.size());
        reportInt(stats, "去重后索引数", expectedIdx.size(), idx.size());
        reportBool(stats, "去重后点序列一致", true,
                   vec2ListEqual(poly, expectedPoly, eps));
        reportBool(stats, "去重后索引序列一致", true,
                   intListEqual(idx, expectedIdx));
    }
    {
        // 全重复（全部点几乎相同）：最终应剩 1 个点
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(0.0, 0.0),
                                  Vec2(0.0, 0.0)};
        std::vector<int> idx = {0, 1, 2};
        rmDuplicatesWithIdx(poly, idx, eps);
        reportInt(stats, "全重复去重后点数", 1, poly.size());
        reportInt(stats, "全重复去重后索引数", 1, idx.size());
    }
    {
        // 近似重复（部分相邻点几乎相同）
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                  Vec2(1.0 + 5e-10, 0.0), Vec2(2.0, 0.0)};
        std::vector<int> idx = {0, 1, 2, 3};
        rmDuplicatesWithIdx(poly, idx, eps);
        std::vector<Vec2> expectedPoly = {Vec2(0.0, 0.0), Vec2(1.0, 0.0),
                                          Vec2(2.0, 0.0)};
        std::vector<int> expectedIdx = {0, 1, 3};
        reportBool(stats, "近似相邻点重复会被去掉", true,
                   vec2ListEqual(poly, expectedPoly, eps));
        reportBool(stats, "近似相邻点重复会被去掉对应索引", true,
                   intListEqual(idx, expectedIdx));
    }

    std::cout << "-------------------- isEar() --------------------"
              << std::endl;

    {
        // 凸多边形里任一顶点都是耳
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(2.0, 0.0),
                                  Vec2(2.0, 2.0), Vec2(0.0, 2.0)};
        reportBool(stats, "多边形全为耳", true,
                   isEar(3, 0, 1, poly, eps));
    }
    {
        // 凹顶点一定不是耳（反射角）
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(4.0, 0.0),
                                  Vec2(4.0, 4.0), Vec2(2.0, 1.0),
                                  Vec2(0.0, 4.0)};
        reportBool(stats, "凹顶点", false,
                   isEar(2, 3, 4, poly, eps));
    }
    {
        // 凸顶点但三角形包含其他顶点
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(4.0, 0.0),
                                  Vec2(4.0, 4.0), Vec2(0.0, 4.0),
                                  Vec2(2.0, 2.0)};
        reportBool(stats, "三角形内含有其他顶点", false,
                   isEar(0, 1, 2, poly, eps));
    }
    {
        // 对角线与边严格相交
        std::vector<Vec2> poly = {Vec2(0.0, 0.0), Vec2(4.0, 0.0),
                                  Vec2(4.0, 3.0), Vec2(2.0, 1.0),
                                  Vec2(4.0, 6.0), Vec2(0.0, 6.0)};
        reportBool(stats, "对角线与边严格相交", false,
                   isEar(0, 1, 2, poly, eps));
    }

    std::cout << "TOTAL: pass=" << stats.pass << " fail=" << stats.fail << std::endl;
    return (stats.fail == 0) ? 0 : 1;
}
