// 主程序
// 读取数据集文件 -> 调用 EarClipping 三角化 -> 命令行打印三角形索引

// -------------------- 数据集文件格式约定 --------------------
// 1) 以 '#' 开头的行表示注释行
// 2) 空行会被忽略
// 3) 一个测试用例（一个多边形）由两部分组成：
//    - 整数 n：表示该用例的顶点数
//    - 接下来 n 行：每行表示一个顶点坐标
//    - 写法："x, y"，"x,y" 或 "x y"

#include "alg/ear-clipping.hpp"
#include "util/dataset_io.hpp"

#include <array>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    /*
     * @brief: 主函数，完成 EarClipping 算法的命令行演示
     * @method: 读取数据集 -> 调用三角化算法 -> 打印结果
     * @usage:
     *   1) 默认读取（./data/triangulate.txt）：
     *      ./build/triangulate.exe
     *   2) 指定文件路径：
     *      ./build/triangulate.exe ./data/triangulate.txt
     *
     * @input: 数据集文件（可包含多个用例）
     * @output: 对每个用例打印三角形索引集合
     */

    // 选择数据集文件路径：优先使用命令行参数，否则使用默认路径
    const std::string filePath = (argc >= 2)
                                     ? std::string(argv[1])
                                     : std::string("./data/triangulate.txt");

    std::vector<DatasetCase> cases;
    try {
        cases = loadDatasetCases(filePath);
    } catch (std::exception& e) {
        std::cerr << "无法读取数据集文件：" << filePath << std::endl
                  << "ERROR: " << e.what() << std::endl;
        return 1;
    }

    for (auto& c : cases) {
        std::cout << "CASE " << c.id << " n=" << c.points.size() << std::endl;
        try {
            const double eps = 1e-9;
            std::vector<std::array<int, 3>> triangles =
                triangulate(c.points, eps);
            std::cout << triangles.size() << std::endl;
            for (auto& t : triangles) {
                std::cout << t[0] << " " << t[1] << " " << t[2] << std::endl;
            }
        } catch (std::exception& e) {
            std::cout << "ERROR: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    return 0;
}