// 数据集批量生成工具
#include "../alg/vec2.hpp"
#include "dataset_io.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

static constexpr double PI = 3.1415926535897932384626433832795;

// 顶点生成选项
struct ConvexGenConfig {
    double radius = 100.0;         // 基础半径
    double radiusJitter = 0.15;    // 半径抖动比例（0 表示全在同一圆上）
    Vec2 center = Vec2(0.0, 0.0);  // 圆心
};

static std::vector<Vec2> genRandomConvexPolygon(int n,
                                                std::mt19937_64& rng,
                                                const ConvexGenConfig& cfg) {
    /*
     * @brief: 生成一个随机逆时针凸多边形
     * @method: 圆形抖动法（凸多边形可以视作特殊的圆）
     * - 生成 n 个随机角度 theta，排序
     * - 对每个角度生成一个半径 r（在 [radius*(1-j), radius*(1+j)] 内）
     * - 顶点坐标：center + (r*cos(theta), r*sin(theta))
     * - 由于角度已排序，按该顺序连接即可得到逆时针简单凸多边形
     *
     * @param: n 顶点数（>= 3）
     *         rng 随机数引擎
     *         cfg 生成参数
     * @return: 多边形顶点序列
     */
    if (n < 3)
        throw std::invalid_argument(
            "genRandomConvexPolygon: 顶点生成数 n 必须不小于 3");
    if (cfg.radius <= 0.0)
        throw std::invalid_argument(
            "genRandomConvexPolygon: 顶点生成基础半径 radius 必须大于 0");
    if (cfg.radiusJitter < 0.0)
        throw std::invalid_argument(
            "genRandomConvexPolygon: 顶点生成半径抖动 radiusJitter 必须不小于 "
            "0");

    std::uniform_real_distribution<double> angleDist(
        0.0, 2.0 * PI);  // 角度值的连续均匀分布
    double j = cfg.radiusJitter;
    double rMin = cfg.radius * (1.0 - j);
    double rMax = cfg.radius * (1.0 + j);
    std::uniform_real_distribution<double> radiusDist(
        rMin, rMax);  // 半径值的连续均匀分布
    // 生成随机角度值
    std::vector<double> angles;
    angles.reserve(n);
    for (int i = 0; i < n; i++)
        angles.push_back(angleDist(rng));
    std::sort(angles.begin(), angles.end());
    // 生成随机顶点
    std::vector<Vec2> poly;
    poly.reserve(n);
    for (int i = 0; i < n; i++) {
        double theta = angles[i];
        double r = radiusDist(rng);  // 生成随机半径值
        poly.emplace_back(cfg.center.x + r * std::cos(theta),
                          cfg.center.y + r * std::sin(theta));
    }

    return poly;
}

static std::vector<std::vector<Vec2>> genConvexDataset(
    const std::vector<int>& nList,
    int casesPerN,
    std::uint64_t seed,
    const ConvexGenConfig& cfg) {
    /*
     * @brief: 批量生成凸多边形数据集
     * @method:
     * - 对 nList 中的每个顶点数 n，生成 casesPerN 个随机凸多边形
     * - 结果按生成顺序输出
     *
     * @param: nList 顶点数列表
     *         casesPerN 每个 n 生成的用例数
     *         seed 随机种子（保证可复现）
     *         cfg 生成参数
     * @return: 多边形列表
     */
    if (casesPerN <= 0)
        throw std::invalid_argument(
            "genConvexDataset: 每个顶点数 n 生成的用例数 casesPerN 必须大于 0");
    // 初始化随机数引擎
    std::mt19937_64 rng(seed);

    std::vector<std::vector<Vec2>> polys;
    polys.reserve(nList.size() * casesPerN);
    // 调用 genRandomConvexPolygon 生成多边形
    for (int n : nList) {
        for (int i = 0; i < casesPerN; i++)
            polys.push_back(genRandomConvexPolygon(n, rng, cfg));
    }

    return polys;
}

// 用户命令行交互选项
struct Options {
    // 输出
    std::string outPath = "./data/custom.txt";
    std::uint64_t seed = 19700101;

    // 生成模式
    // - convex: 生成 cases 个凸多边形（每个用例的顶点数量 n 可固定或随机）
    // - convex-list: 对 nList 中每个顶点数 n，生成 casesPerN 个凸多边形
    std::string mode = "convex";

    // convex 模式参数
    int cases = 1;           // 用例数
    bool useFixedN = false;  // 是否使用固定的顶点数
    int nFixed = 0;          // 固定的顶点数
    int nMin = 3;            // 最小顶点数
    int nMax = 30;           // 最大顶点数

    // convex-list 模式参数
    std::vector<int> nList;  // 顶点数列表
    int casesPerN = 10;      // 每个顶点数所需生成的用例数

    // 几何形状参数
    ConvexGenConfig cfg;
};

static void printUsage() {
    // help 内容
    std::cout
        << "dataset_gen.exe [options]\n\n"
        << "生成数据集文件（n + n 行顶点坐标），可供 cli/main/benchmark "
           "使用。\n\n"
        << "Options:\n"
        << "  --out <path>                 输出数据集路径（默认 "
           "./data/custom.txt）\n"
        << "  --seed <uint64>              随机种子（默认 19700101）\n"
        << "  --mode convex|convex-list    生成模式（默认 convex）\n"
        << "\n"
        << "convex 模式（默认，适合快速生成一个用例）：\n"
        << "  --cases <int>                生成的用例数（默认 1）\n"
        << "  --n <int>                    固定顶点数 "
           "n（>=3）。若不指定，则为每个用例随机生成 n\n"
        << "  --n-min <int>                随机 n 的下界（默认 3）\n"
        << "  --n-max <int>                随机 n 的上界（默认 30）\n"
        << "\n"
        << "convex-list 模式（适合一次生成大量、覆盖多档 n 的用例）：\n"
        << "  --n-list <csv>               顶点数列表，例如 10,20,50,100\n"
        << "  --cases-per-n <int>          每个 n 生成多少个用例（默认 10）\n"
        << "\n"
        << "生成参数（使用圆形抖动法生成凸多边形）：\n"
        << "  --radius <double>            基础半径（默认 100）\n"
        << "  --jitter <double>            半径抖动比例（默认 0.15；0 "
           "表示严格在圆上）\n"
        << "  --center <x,y>               圆心（默认 0,0）\n"
        << "\n"
        << "Examples:\n"
        << "  dataset_gen.exe\n"
        << "  dataset_gen.exe --out ./data/one.txt\n"
        << "  dataset_gen.exe --n 50 --out ./data/n50.txt\n"
        << "  dataset_gen.exe --cases 200 --n-min 3 --n-max 300 --out "
           "./data/mixed.txt\n"
        << "  dataset_gen.exe --mode convex-list --n-list 10,20,50,100,200 "
           "--cases-per-n 50 --out ./data/time.txt"
        << std::endl;
}

static std::vector<int> parseIntListCSV(const std::string& s) {
    /*
     * @brief: 解析 csv 风格的 int 序列字符串，用于 convex-list 模式
     *
     * @param: s 源字符串
     */
    std::vector<int> out;
    std::string token;
    std::stringstream ss(s);
    while (std::getline(ss, token, ',')) {
        if (token.empty())
            continue;
        int v = 0;
        std::stringstream ts(token);
        ts >> v;
        if (!ts)
            throw std::invalid_argument("无法解析 n-list：" + s);
        out.push_back(v);
    }
    if (out.empty())
        throw std::invalid_argument("n-list 不能为空：" + s);

    return out;
}

static bool parseCenter(const std::string& s, Vec2& out) {
    /*
     * @brief: 解析圆心字符串，用于 convex-list 模式
     *
     * @param: s 源字符串
     * @param: out 解析结果
     */
    std::string t = s;
    for (char& ch : t) {
        if (ch == ',')
            ch = ' ';
    }
    std::stringstream ss(t);
    double x = 0.0, y = 0.0;
    ss >> x >> y;
    if (!ss)
        return false;
    std::string extra;
    if (ss >> extra)
        return false;
    out = Vec2(x, y);

    return true;
}

static Options parseArgs(int argc, char** argv) {
    /*
     * @brief: 用户命令行参数解析函数
     *
     * @param: argc 参数数量
     * @param: argv 参数字符
     */
    Options opt;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto needValue = [&](const std::string& name) -> std::string {
            if (i + 1 >= argc)
                throw std::invalid_argument("缺少参数值：" + name);
            i++;
            return std::string(argv[i]);
        };

        if (a == "--help" || a == "-h") {
            printUsage();
            std::exit(0);
        } else if (a == "--out") {
            opt.outPath = needValue("--out");
        } else if (a == "--seed") {
            opt.seed =
                static_cast<std::uint64_t>(std::stoull(needValue("--seed")));
        } else if (a == "--mode") {
            opt.mode = needValue("--mode");
        } else if (a == "--cases") {
            opt.cases = std::stoi(needValue("--cases"));
        } else if (a == "--n") {
            opt.useFixedN = true;
            opt.nFixed = std::stoi(needValue("--n"));
        } else if (a == "--n-min") {
            opt.nMin = std::stoi(needValue("--n-min"));
        } else if (a == "--n-max") {
            opt.nMax = std::stoi(needValue("--n-max"));
        } else if (a == "--n-list") {
            opt.nList = parseIntListCSV(needValue("--n-list"));
        } else if (a == "--cases-per-n") {
            opt.casesPerN = std::stoi(needValue("--cases-per-n"));
        } else if (a == "--radius") {
            opt.cfg.radius = std::stod(needValue("--radius"));
        } else if (a == "--jitter") {
            opt.cfg.radiusJitter = std::stod(needValue("--jitter"));
        } else if (a == "--center") {
            Vec2 c;
            if (!parseCenter(needValue("--center"), c)) {
                throw std::invalid_argument("--center 格式错误，应输入 x,y");
            }
            opt.cfg.center = c;
        } else {
            throw std::invalid_argument("未知参数：" + a);
        }
    }

    if (opt.outPath.empty())
        throw std::invalid_argument("--out 不能为空");
    if (opt.cfg.radius <= 0.0)
        throw std::invalid_argument("radius 必须大于 0");
    if (opt.cfg.radiusJitter < 0.0)
        throw std::invalid_argument("jitter 必须不小于 0");
    if (opt.mode != "convex" && opt.mode != "convex-list")
        throw std::invalid_argument("--mode 取值非法：" + opt.mode);
    if (opt.mode == "convex") {
        if (opt.cases <= 0)
            throw std::invalid_argument("cases 必须大于 0");
        if (opt.useFixedN)
            if (opt.nFixed < 3)
                throw std::invalid_argument("n 必须不小于 3");
        else {
            if (opt.nMin < 3 || opt.nMax < 3 || opt.nMin > opt.nMax)
                throw std::invalid_argument(
                    "n-min/n-max 需满足 3 <= n-min <= n-max");
        }
    }
    if (opt.mode == "convex-list") {
        if (opt.nList.empty())
            throw std::invalid_argument("convex-list 模式必须提供 --n-list");
        for (int n : opt.nList) {
            if (n < 3)
                throw std::invalid_argument("n-list 中存在 n < 3");
        }
        if (opt.casesPerN <= 0)
            throw std::invalid_argument("cases-per-n 必须大于 0");
    }

    return opt;
}

int main(int argc, char** argv) {
    /*
     * @brief: 数据集生成工具主函数
     * @method:
     * - 解析命令行参数：选择生成模式、输出路径、随机种子等
     * - 生成一个或多个凸多边形用例
     * - 使用 dataset_io 的 saveDatasetCases() 写出数据集文件
     *
     * @usage:
     * - 默认生成 1 个用例，n 随机，写入 ./data/custom.txt
     * - 可通过指定 --mode convex-list + --n-list 批量生成不同规模数据集
     */
    // 解析命令行参数
    Options opt;
    try {
        opt = parseArgs(argc, argv);
    } catch (std::exception& e) {
        std::cerr << "参数错误：" << e.what() << "\n" << std::endl;
        printUsage();
        return 2;
    }
    // 生成顶点集
    try {
        std::vector<DatasetCase> cases;
        cases.reserve(1024);

        if (opt.mode == "convex") {
            // convex 模式
            std::mt19937_64 rng(opt.seed);
            std::uniform_int_distribution<int> nDist(opt.nMin, opt.nMax);

            for (int i = 0; i < opt.cases; i++) {
                int n = opt.useFixedN ? opt.nFixed : nDist(rng);
                DatasetCase c;
                c.id = cases.size() + 1;
                c.points = genRandomConvexPolygon(n, rng, opt.cfg);
                cases.push_back(std::move(c));
            }
        } else {
            // convex-list 模式
            auto polys =
                genConvexDataset(opt.nList, opt.casesPerN, opt.seed, opt.cfg);
            cases.reserve(polys.size());
            for (int i = 0; i < polys.size(); i++) {
                DatasetCase c;
                c.id = i + 1;
                c.points = polys[i];
                cases.push_back(std::move(c));
            }
        }
        // 写入数据集文件
        saveDatasetCases(opt.outPath, cases);

        std::cout << "OK" << "\n"
                  << "out=" << opt.outPath << "\n"
                  << "mode=" << opt.mode << "\n"
                  << "seed=" << opt.seed << "\n"
                  << "cases=" << cases.size() << "\n";
        if (opt.mode == "convex") {
            if (opt.useFixedN)
                std::cout << "n=" << opt.nFixed << "\n";
            else
                std::cout << "n_min=" << opt.nMin << "\n" << "n_max=" << opt.nMax << "\n";
        } else {
            std::cout << "cases_per_n=" << opt.casesPerN << "\n";
        }
        std::cout << "radius=" << opt.cfg.radius << "\n";
        std::cout << "jitter=" << opt.cfg.radiusJitter << "\n";
        std::cout << "center=" << opt.cfg.center.x << "," << opt.cfg.center.y
                  << std::endl;
    } catch (std::exception& e) {
        std::cerr << "生成失败：" << e.what() << std::endl;
        return 1;
    }

    return 0;
}
