// 单元测试：geometry.hpp
#include "test.hpp"
#include "../src/alg/geometry.hpp"
// orient()：逆时针、顺时针、共线
// pointIsOnSegment()：端点、内部点、延长线上的点、近似共线
// segIsStrictIntersect()：标准 X 型相交、仅端点相交、共线重叠
#include <iostream>
#include <string>

// 误差
static const double eps = 1e-9;

int main() {
    TestStats stats;

    std::cout << "-------------------- orient() --------------------"
              << std::endl;

    {
        // 逆时针：A(0,0), B(1,0), C(0,1)
        Vec2 A(0.0, 0.0), B(1.0, 0.0), C(0.0, 1.0);
        reportInt(stats, "逆时针输入", 1, orient(A, B, C, eps));
    }
    {
        // 顺时针：A(0,0), B(1,0), C(0,-1)
        Vec2 A(0.0, 0.0), B(1.0, 0.0), C(0.0, -1.0);
        reportInt(stats, "顺时针输入", -1, orient(A, B, C, eps));
    }
    {
        // 共线（水平线）：A(0,0), B(2,0), C(5,0)
        Vec2 A(0.0, 0.0), B(2.0, 0.0), C(5.0, 0.0);
        reportInt(stats, "水平线上共线", 0, orient(A, B, C, eps));
    }
    {
        // 共线（斜线 y=x）：A(0,0), B(2,2), C(5,5)
        Vec2 A(0.0, 0.0), B(2.0, 2.0), C(5.0, 5.0);
        reportInt(stats, "斜线上共线", 0, orient(A, B, C, eps));
    }
    {
        // 近似共线：叉积=5e-10 < eps，应被视作共线
        Vec2 A(0.0, 0.0), B(1.0, 0.0), C(2.0, 5e-10);
        reportInt(stats, "强近似共线", 0, orient(A, B, C, eps));
    }
    {
        // 近似共线：叉积=2e-9 > eps，应被视作逆时针
        Vec2 A(0.0, 0.0), B(1.0, 0.0), C(2.0, 2e-9);
        reportInt(stats, "弱近似共线", 1, orient(A, B, C, eps));
    }

    std::cout << "-------------------- pointIsOnSegment() --------------------"
              << std::endl;

    {
        Vec2 A(0.0, 0.0), B(10.0, 0.0);
        reportBool(stats, "P 在端点 A", true,
                   pointIsOnSegment(Vec2(0.0, 0.0), A, B, eps));
        reportBool(stats, "P 在端点 B", true,
                   pointIsOnSegment(Vec2(10.0, 0.0), A, B, eps));
        reportBool(stats, "P 在线段内部", true,
                   pointIsOnSegment(Vec2(3.0, 0.0), A, B, eps));
        reportBool(stats, "P 在右延长线上", false,
                   pointIsOnSegment(Vec2(12.0, 0.0), A, B, eps));
        reportBool(stats, "P 在左延长线上", false,
                   pointIsOnSegment(Vec2(-2.0, 0.0), A, B, eps));
        reportBool(stats, "P 与 AB 不共线", false,
                   pointIsOnSegment(Vec2(3.0, 1e-3), A, B, eps));
        reportBool(stats, "P 与 AB 共线", true,
                   pointIsOnSegment(Vec2(5.0, 5e-10), A, B, eps));
    }

    std::cout
        << "-------------------- segIsStrictIntersect() --------------------"
        << std::endl;

    {
        // 标准 X 型严格相交
        Vec2 A(0.0, 0.0), B(10.0, 10.0), C(0.0, 10.0), D(10.0, 0.0);
        reportBool(stats, "标准 X 型严格相交", true,
                   segIsStrictIntersect(A, B, C, D, eps));
    }
    {
        // 仅端点相交：严格相交应为 false
        Vec2 A(0.0, 0.0), B(10.0, 0.0), C(10.0, 0.0), D(10.0, 10.0);
        reportBool(stats, "仅端点相交", false,
                   segIsStrictIntersect(A, B, C, D, eps));
    }
    {
        // 平行分离：不相交
        Vec2 A(0.0, 0.0), B(10.0, 0.0), C(0.0, 1.0), D(10.0, 1.0);
        reportBool(stats, "平行分离", false,
                   segIsStrictIntersect(A, B, C, D, eps));
    }
    {
        // 共线重叠：严格相交应为 false
        Vec2 A(0.0, 0.0), B(10.0, 0.0), C(5.0, 0.0), D(15.0, 0.0);
        reportBool(stats, "共线重叠", false,
                   segIsStrictIntersect(A, B, C, D, eps));
    }
    {
        // 共线不重叠：严格相交应为 false
        Vec2 A(0.0, 0.0), B(10.0, 0.0), C(11.0, 0.0), D(20.0, 0.0);
        reportBool(stats, "共线不重叠", false,
                   segIsStrictIntersect(A, B, C, D, eps));
    }

    std::cout << "TOTAL: pass=" << stats.pass << " fail=" << stats.fail << std::endl;
    return (stats.fail == 0) ? 0 : 1;
}