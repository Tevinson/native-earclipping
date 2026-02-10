
// 三角化算法基准测试

// 测试指标：
// 1) 时间复杂度：O(exp(n))（运行时间随数据规模增长情况）
// 2) 面积误差：|Area(poly) - Sum(Area(triangles))|
//   （多边形面积与三角形面积和的误差）
// 3) 异常分类统计：
//    OK / invalid_argument / runtime_error / other

#include "alg/ear-clipping.hpp"
#include "alg/polygon.hpp"
#include "util/dataset_io.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// -------------------- 测试实验工具 --------------------
// 实验种类
enum class ExpKind {
    All,
    Time,
    Area,
    Exceptions,
};
// 实验选项
struct Options {
    ExpKind exp = ExpKind::All;

    // 三个实验的数据集路径
    std::string timeDatasetPath;
    bool timeDatasetProvided = false;  // 时间复杂度实验需要显式传入数据集路径
    std::string areaDatasetPath = "./data/triangulate.txt";
    std::string exceptionsDatasetPath = "./data/triangulate.txt";
    double eps = 1e-9;
    int timeReps = 3; // 时间复杂度实验中，每个用例的重复测试次数
};

static void printUsage() {
    // help 内容
    std::cout
        << "benchmark.exe [options]\n\n"
        << "三角化算法基准测试，包含时间复杂度实验、面积误差实验和异常分类统计实验。\n\n"
        << "Options:\n"
        << "  --exp all|time|area|exceptions  "
           "选择实验：全部|时间复杂度|面积误差|异常分类统计（默认 all）\n"
        << "  --time-dataset <path>           "
           "时间复杂度实验数据集路径（time/all 实验必须显式提供）\n"
        << "  --area-dataset <path>           面积误差实验数据集路径（默认 ./data/triangulate.txt）\n"
        << "  --exceptions-dataset <path>     异常分类统计实验数据集路径（默认 ./data/triangulate.txt）\n"
        << "  --eps <double>                  浮点数比较误差（默认 1e-9）\n"
        << "\n"
        << "时间复杂度实验:\n"
        << "  --time-reps <int>               每个用例的重复测试次数（默认 3）\n"
        << "\n"
        << "Examples:\n"
        << "  benchmark.exe\n"
        << "  benchmark.exe --exp time --time-dataset ./data/time.txt --time-reps 5\n"
        << "  benchmark.exe --exp all --time-dataset ./data/time.txt "
        	 "--area-dataset ./data/triangulate.txt --exceptions-dataset ./data/triangulate.txt\n"
        << "  benchmark.exe --exp area --area-dataset ./data/triangulate.txt"
        << std::endl;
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
        } else if (a == "--exp") {
            std::string v = needValue("--exp");
            if (v == "all") {
                opt.exp = ExpKind::All;
            } else if (v == "time") {
                opt.exp = ExpKind::Time;
            } else if (v == "area") {
                opt.exp = ExpKind::Area;
            } else if (v == "exceptions") {
                opt.exp = ExpKind::Exceptions;
            } else {
                throw std::invalid_argument("--exp 取值非法：" + v);
            }
        } else if (a == "--time-dataset") {
            opt.timeDatasetPath = needValue("--time-dataset");
            opt.timeDatasetProvided = true;
        } else if (a == "--area-dataset") {
            opt.areaDatasetPath = needValue("--area-dataset");
        } else if (a == "--exceptions-dataset") {
            opt.exceptionsDatasetPath = needValue("--exceptions-dataset");
        } else if (a == "--eps") {
            opt.eps = std::stod(needValue("--eps"));
        } else if (a == "--time-reps") {
            opt.timeReps = std::stoi(needValue("--time-reps"));
        } else {
            throw std::invalid_argument("未知参数：" + a);
        }
    }

    if (opt.timeReps <= 0)
        throw std::invalid_argument("time-reps 必须为正整数");
    // 时间复杂度实验需要显式提供数据集路径
    if ((opt.exp == ExpKind::Time || opt.exp == ExpKind::All) &&
        !opt.timeDatasetProvided)
        throw std::invalid_argument(
            "时间复杂度实验必须显式指定 --time-dataset <path>");

    return opt;
}

static double triangleAreaAbs(const Vec2& a, const Vec2& b, const Vec2& c) {
    // 计算单个三角形面积：|cross(b-a, c-a)| / 2
    return std::abs(pCross(a, b, c)) / 2.0;
}
// 异常分类类型
struct ExceptionStats {
    int ok = 0;
    int invalid = 0;
    int runtime = 0;
    int other = 0;
};

static ExceptionStats classifyDatasetExceptions(
    const std::vector<DatasetCase>& cases,
    double eps,
    bool printPerCase) {
    /*
     * @brief: 对数据集中的用例逐个调用 triangulate()，统计异常类别
     * @method:
     * - 成功：OK
     * - 捕获 invalid_argument：INVALID
     * - 捕获 runtime_error：RUNTIME
     * - 其他 std::exception：OTHER
     *
     * @param: cases 数据集用例
     *         eps 浮点数比较误差
     *         printPerCase 是否输出每个 case 的分类结果
     * @return: 统计汇总
     */
    ExceptionStats st;
    if (printPerCase)
        std::cout << "case_id,n_input,status,message" << std::endl;

    for (auto& c : cases) {
        try {
            (void)triangulate(c.points, eps);
            st.ok++;
            if (printPerCase)
                std::cout << c.id << "," << c.points.size() << ",OK,"
                          << std::endl;
        } catch (std::invalid_argument& e) {
            st.invalid++;
            if (printPerCase)
                std::cout << c.id << "," << c.points.size() << ",INVALID,\""
                          << e.what() << "\"" << std::endl;
        } catch (std::runtime_error& e) {
            st.runtime++;
            if (printPerCase)
                std::cout << c.id << "," << c.points.size() << ",RUNTIME,\""
                          << e.what() << "\"" << std::endl;
        } catch (std::exception& e) {
            st.other++;
            if (printPerCase)
                std::cout << c.id << "," << c.points.size() << ",OTHER,\""
                          << e.what() << "\"" << std::endl;
        }
    }
    return st;
}

// -------------------- 测试实验 Runner --------------------
static void runAreaErrorExperiment(const std::string& datasetPath, double eps) {
    /*
     * @brief: 面积误差实验
     * @method:
     * - 对每个用例：复制一份顶点集做预处理（rmDuplicatesWithIdx + ensureCCW +
     * isSimplePoly）
     * - 若预处理不通过，记为 INVALID，并跳过误差统计
     * - 若 triangulate() 抛出 runtime_error，记为 RUNTIME
     * - 对 OK 的用例：
     *   polyArea（多边形面积） = |signedPolyArea(preprocessedPoly)|
     *   triangleSum（三角形面积和）  = sum(|area(triangle)|)
     *   absErr（绝对误差）  = |polyArea - triangleSum|
     *   relErr（相对误差）  = absErr / max(polyArea, tiny)
     *
     * @param: datasetPath 数据集路径
     *         eps 浮点数比较误差
     */
    auto cases = loadDatasetCases(datasetPath);

    std::cout << "# 面积误差实验 (CSV)\n";
    std::cout << "case_id,n_input,n_after_pre,triangles,poly_area,tri_sum_area,"
                 "abs_err,rel_err"
              << std::endl;

    int okCount = 0;
    double absErrSum = 0.0;
    double relErrSum = 0.0;
    double absErrMax = 0.0;
    double relErrMax = 0.0;

    for (auto& c : cases) {
        std::vector<Vec2> poly = c.points;
        std::vector<int> idx;
        idx.reserve(poly.size());
        for (int i = 0; i < poly.size(); i++)
            idx.push_back(i);

        // 预处理，确保用例与三角化算法预处理后的多边形一致
        try {
            rmDuplicatesWithIdx(poly, idx, eps);
            if (poly.size() < 3)
                throw std::invalid_argument(
                    "输入点集无法构成多边形：顶点数小于3");
            if (ensureCCW(poly, eps))
                std::reverse(idx.begin(), idx.end());
            if (!isSimplePoly(poly, eps))
                throw std::invalid_argument("输入点集无法构成简单多边形");
        } catch (std::exception& e) {
            // INVALID：输出占位行
            std::cout << c.id << "," << c.points.size() << "," << poly.size()
                      << ",0,0,0,0,0" << std::endl;
            continue;
        }

        // 三角化
        std::vector<std::array<int, 3>> triangles;
        try {
            triangles = triangulate(c.points, eps);
        } catch (std::exception& e) {
            // RUNTIME/OTHER：输出占位行
            std::cout << c.id << "," << c.points.size() << "," << poly.size()
                      << ",0,0,0,0,0" << std::endl;
            continue;
        }

        double polyArea = std::abs(signedPolyArea(poly));
        double triangleSum = 0.0;
        for (auto& t : triangles)
            triangleSum +=
                triangleAreaAbs(c.points[t[0]], c.points[t[1]], c.points[t[2]]);
        // 计算单个误差
        double absErr = std::abs(polyArea - triangleSum);
        double denom =
            std::max(polyArea, eps);  // 分母保护，防止数值爆炸或除以 0
        double relErr = absErr / denom;

        std::cout << c.id << "," << c.points.size() << "," << poly.size() << ","
                  << triangles.size() << "," << std::setprecision(17)
                  << polyArea << "," << std::setprecision(17) << triangleSum
                  << "," << std::setprecision(17) << absErr << ","
                  << std::setprecision(17) << relErr << std::endl;

        okCount++;
        absErrSum += absErr;
        relErrSum += relErr;
        absErrMax = std::max(absErrMax, absErr);
        relErrMax = std::max(relErrMax, relErr);
    }

    std::cout << "\n# 面积误差实验 (SUMMARY)\n"
              << "ok_cases," << okCount << std::endl;
    if (okCount > 0) {
        std::cout << "平均绝对误差：" << std::setprecision(17)
                  << (absErrSum / okCount) << std::endl;
        std::cout << "平均相对误差：" << std::setprecision(17)
                  << (relErrSum / okCount) << std::endl;
        std::cout << "最大绝对误差：" << std::setprecision(17) << absErrMax
                  << std::endl;
        std::cout << "最大相对误差：" << std::setprecision(17) << relErrMax
                  << std::endl;
    }
    std::cout << std::endl;
}

static void runExceptionExperiment(const std::string& datasetPath, double eps) {
    /*
     * @brief: 异常分类统计实验
     * @method: 对每个用例调用 triangulate() 并分类统计
     *
     * @param: datasetPath 数据集路径
     *         eps 浮点数比较误差
     */
    auto cases = loadDatasetCases(datasetPath);
    ExceptionStats st = classifyDatasetExceptions(cases, eps, false);

    int total = st.ok + st.invalid + st.runtime + st.other;
    std::cout << "# 异常分类统计实验 (SUMMARY)\n"
              << "dataset: " << datasetPath << "\n"
              << "total_cases: " << total << "\n"
              << "ok: " << st.ok << "\n"
              << "invalid_argument: " << st.invalid << "\n"
              << "runtime_error: " << st.runtime << "\n"
              << "other_exception: " << st.other << "\n"
              << std::endl;
}

static void runTimeExperiment(const Options& opt) {
    /*
     * @brief: 时间复杂度实验
     * @method:
     * - 只读取数据集，对数据集中每个用例重复 triangulate() reps 次
     * - 按顶点数 n 分组输出统计
     *
     * @param: opt 实验选项
     */
    auto cases = loadDatasetCases(opt.timeDatasetPath);
    if (cases.empty())
        throw std::invalid_argument("时间复杂度实验数据集为空：" +
                                    opt.timeDatasetPath);

    std::cout << "# 时间复杂度实验 (CSV)\n"
              << "# dataset=" << opt.timeDatasetPath << "\n"
              << "n,cases,reps,avg_us,median_us,min_us,max_us" << std::endl;

    // 按顶点数 n 分组
    std::vector<int> nKeys;
    std::vector<int> caseCount;
    std::vector<std::vector<long long>> samplesByN;
    for (auto& c : cases) {
        int n = c.points.size();
        int pos = -1;
        for (int i = 0; i < nKeys.size(); i++) {
            if (nKeys[i] == n) {
                pos = i;
                break;
            }
        }
        if (pos < 0) {
            nKeys.push_back(n);
            caseCount.push_back(0);
            samplesByN.emplace_back();
            pos = static_cast<int>(nKeys.size()) - 1;
        }
        caseCount[pos]++;

        for (int r = 0; r < opt.timeReps; r++) {
            auto t0 = std::chrono::high_resolution_clock::now();
            (void)triangulate(c.points, opt.eps);
            auto t1 = std::chrono::high_resolution_clock::now();
            auto us =
                std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0)
                    .count();
            samplesByN[pos].push_back(us);
        }
    }

    // 让输出按顶点数 n 升序
    std::vector<int> order(nKeys.size());
    for (int i = 0; i < order.size(); i++)
        order[i] = i;
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return nKeys[a] < nKeys[b]; });

    for (int idx : order) {
        auto& samples = samplesByN[idx];
        if (samples.empty())
            continue;

        auto minmax = std::minmax_element(samples.begin(), samples.end());
        long long minUs = *minmax.first;
        long long maxUs = *minmax.second;
        long long sumUs = std::accumulate(samples.begin(), samples.end(), 0LL);
        double avgUs =
            static_cast<double>(sumUs) / static_cast<double>(samples.size());
        std::nth_element(samples.begin(), samples.begin() + samples.size() / 2,
                         samples.end());
        long long medUs = samples[samples.size() / 2];

        std::cout << nKeys[idx] << "," << caseCount[idx] << "," << opt.timeReps
                  << "," << std::setprecision(17) << avgUs << "," << medUs
                  << "," << minUs << "," << maxUs << std::endl;
    }

    std::cout << std::endl;
}

int main(int argc, char** argv) {
    /*
     * @brief: 实验主函数：运行三项基准测试实验
     *
     * @usage:
     * - 默认运行 all
     * - 可用 --exp 选择单项实验
     * - 时间复杂度实验需要显式指定 --time-dataset
     */
    Options opt;
    try {
        opt = parseArgs(argc, argv);
    } catch (std::exception& e) {
        std::cerr << "参数错误：" << e.what() << "\n" << std::endl;
        printUsage();
        return 2;
    }

    try {
        if (opt.exp == ExpKind::All || opt.exp == ExpKind::Time)
            runTimeExperiment(opt);
        if (opt.exp == ExpKind::All || opt.exp == ExpKind::Area)
            runAreaErrorExperiment(opt.areaDatasetPath, opt.eps);
        if (opt.exp == ExpKind::All || opt.exp == ExpKind::Exceptions)
            runExceptionExperiment(opt.exceptionsDatasetPath, opt.eps);
    } catch (std::exception& e) {
        std::cerr << "运行失败：" << e.what() << std::endl;
        return 1;
    }

    return 0;
}
