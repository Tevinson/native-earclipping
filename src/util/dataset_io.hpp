#pragma once
// 数据集文件 I/O 工具声明
#include <string>
#include <vector>
#include "../alg/vec2.hpp"

struct DatasetCase {
    int id = 0;
    std::vector<Vec2> points;
};

// 读取数据集文件
std::vector<DatasetCase> loadDatasetCases(const std::string& filePath);

// 将用例写回数据集文件
void saveDatasetCases(const std::string& filePath,
                      const std::vector<DatasetCase>& cases);
