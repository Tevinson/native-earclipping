// 单元测试：vec2.hpp
#include "test.hpp"
#include "../src/alg/vec2.hpp"
// 点乘和叉乘：正负号、零、交换性
// 浮点比较：误差
// Vec2 比较：扰动
#include <iostream>
#include <string>

// 误差
static const double eps = 1e-9;

int main() {
    TestStats stats;

    Vec2 pO(0.0, 0.0);
    Vec2 pA(1.5, -1.0);
    Vec2 pB(-1.5, 1.0);
    Vec2 vOA(pO, pA);
    Vec2 vOB(pO, pB);

    std::cout
        << "-------------------- 点乘测试 --------------------"
        << std::endl;
    
    double dotRes = dot(vOA, vOB);
    reportNear(stats, "点乘结果", -3.25, dotRes, eps);
    reportBool(stats, "点乘交换性验证", true,
               doubleIsEqual(dot(vOA, vOB), dot(vOB, vOA), eps));

    std::cout
        << "-------------------- 叉乘测试 --------------------"
        << std::endl;
    
    reportNear(stats, "向量叉乘结果", 0.0, vCross(vOA, vOB), eps);
    reportBool(stats, "向量叉乘反交换性验证", true,
               doubleIsEqual(vCross(vOA, vOB), -vCross(vOB, vOA), eps));
    reportNear(stats, "点叉乘结果", 0.0, pCross(pO, pA, pB), eps);

    vOB.x = 2.0 * vOA.x;
    vOB.y = 2.0 * vOA.y;
    reportBool(stats, "平行向量叉乘为零验证", true,
               doubleIsEqual(vCross(vOA, vOB), 0.0, eps));

    std::cout
        << "-------------------- 浮点比较 --------------------"
        << std::endl;
    
    double x = 0.0;
    double y = 0.6 * eps;
    double z = 1.2 * eps;
    reportBool(stats, "0 与小误差取等结果", true, doubleIsEqual(x, y, eps));
    reportBool(stats, "0 与大误差取等结果", false, doubleIsEqual(x, z, eps));
    reportBool(stats, "小误差与大误差取等结果", true, doubleIsEqual(y, z, eps));

    std::cout
        << "-------------------- Vec2 比较 --------------------"
        << std::endl;
    
    pA.y = -pA.y;
    pB.x = -pB.x;
    reportBool(stats, "扰动前 Vec2 取等结果", true, vec2IsEqual(pA, pB, eps));
    pA.x -= z;
    reportBool(stats, "扰动后 Vec2 取等结果", false, vec2IsEqual(pA, pB, eps));

    std::cout << "TOTAL: pass=" << stats.pass << " fail=" << stats.fail << std::endl;
    return (stats.fail == 0) ? 0 : 1;
}