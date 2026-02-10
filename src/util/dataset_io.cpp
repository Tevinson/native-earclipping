// 数据集文件 I/O 工具实现
#include "dataset_io.hpp"
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

static std::string trim(const std::string& s) {
    /*
     * @brief: 去掉字符串两端空白字符（空格、\t、\r、\n）
     * @method: 移动首尾指针到（倒数）第一个非空字符，返回子串
     *
     * @param: s 输入字符串
     * @return: 去空字符串
     */
    int head = 0;
    while (head < static_cast<int>(s.size()) &&
           std::isspace(static_cast<unsigned char>(s[head]))) {
        head++;
    }
    if (head == static_cast<int>(s.size())) {
        return "";
    }
    int tail = static_cast<int>(s.size()) - 1;
    while (tail > head && std::isspace(static_cast<unsigned char>(s[tail]))) {
        tail--;
    }
    return s.substr(static_cast<size_t>(head),
                    static_cast<size_t>(tail - head + 1));
}

static bool readNextContentLine(std::istream& in, std::string& outLine) {
    /*
     * @brief: 读取数据文件中的一行有效内容
     * @method:
     * - 读到 EOF 返回 false
     * - 跳过空行
     * - 跳过注释行（# 开头）
     * - 支持行尾注释：截断 '#'
     * - 兼容 Windows 文本行末尾的 '\r'
     *
     * @param: in 输入流
     *         outLine 输出行
     * @return: 是否读取到有效内容行
     */
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const size_t sharp = line.find('#');
        if (sharp != std::string::npos) {
            line = line.substr(0, sharp);
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }
        if (!line.empty() && line[0] == '#') {
            continue;
        }

        outLine = line;
        return true;
    }
    return false;
}

static bool parseIntLine(const std::string& line, int& n) {
    /*
     * @brief: 解析表示顶点数的单行整数 n
     * @method: stringstream 读取一个整数，且要求整行只有这一个整数
     *
     * @param: line 输入行
     *         n 输出整数
     * @return: 解析成功且 n >= 0 返回 true，否则 false
     */
    std::stringstream ss(line);
    ss >> n;
    return ss && ss.eof() && n >= 0;
}

static bool parsePointLine(std::string line, Vec2& p) {
    /*
     * @brief: 解析表示顶点坐标的行
     * @method: 把逗号 ',' 全部替换成空格，再用 stringstream 解析两个 double
     *
     * @param: line 输入行
     *         p 输出点
     * @return: 解析是否成功
     */
    for (char& ch : line) {
        if (ch == ',') {
            ch = ' ';
        }
    }

    std::stringstream ss(line);
    double x = 0.0, y = 0.0;
    ss >> x >> y;
    if (!ss) {
        return false;
    }

    std::string extra;
    if (ss >> extra) {
        return false;
    }

    p = Vec2(x, y);
    return true;
}

std::vector<DatasetCase> loadDatasetCases(const std::string& filePath) {
    /*
     * @brief: 从数据集文件读取所有用例
     * @method:
     * - 数据集格式：每个用例为一行 n + 后续 n 行点坐标
     * - 支持：空行、注释行、行尾注释
     * - 任意解析失败会抛出异常，便于上层统一处理
     *
     * @param: filePath 数据集文件路径
     * @return: 用例列表（按读取顺序，id 从 1 开始）
     */
    std::ifstream fin(filePath);
    if (!fin.is_open()) {
        throw std::runtime_error("无法打开数据集文件：" + filePath);
    }

    std::vector<DatasetCase> cases;
    std::string line;
    int caseId = 0;

    while (true) {
        if (!readNextContentLine(fin, line)) {
            break;
        }

        int n = -1;
        if (!parseIntLine(line, n) || n <= 0) {
            throw std::runtime_error("CASE " + std::to_string(caseId + 1) +
                                     " 读取 n 失败：" + line);
        }

        std::vector<Vec2> poly;
        poly.reserve(static_cast<size_t>(n));

        for (int i = 0; i < n; i++) {
            if (!readNextContentLine(fin, line)) {
                throw std::runtime_error("CASE " + std::to_string(caseId + 1) +
                                         " 数据不足：期望读取 " +
                                         std::to_string(n) +
                                         " 个点，但提前到达文件末尾");
            }
            Vec2 p;
            if (!parsePointLine(line, p)) {
                throw std::runtime_error("CASE " + std::to_string(caseId + 1) +
                                         " 点格式错误：" + line);
            }
            poly.push_back(p);
        }

        caseId++;
        DatasetCase c;
        c.id = caseId;
        c.points = std::move(poly);
        cases.push_back(std::move(c));
    }

    return cases;
}

void saveDatasetCases(const std::string& filePath,
                      const std::vector<DatasetCase>& cases) {
    /*
     * @brief: 将用例写入数据集文件
     * @method:
     * - 输出格式严格为：n + n 行顶点坐标
     * - 坐标使用 "x, y" 形式，便于阅读
     *
     * @param: filePath 输出文件路径
     *         cases 用例列表
     */
    std::ofstream fout(filePath);
    if (!fout.is_open()) {
        throw std::runtime_error("无法写入数据集文件：" + filePath);
    }

    for (size_t ci = 0; ci < cases.size(); ci++) {
        auto& poly = cases[ci].points;
        fout << poly.size() << "\n";
        for (auto& p : poly) {
            fout << p.x << ", " << p.y << "\n";
        }
        if (ci + 1 < cases.size()) {
            fout << "\n";
        }
    }
}
