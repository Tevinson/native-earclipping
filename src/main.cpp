// SFML 可视化主程序

// 目标：把 LeetCode 风格的 cli.cpp 做成便于展示的交互式可视化程序：
//      - 读取数据集文件的多个用例，并作预处理
//      - 在三角化算法中插入 SFML 可视化逻辑，实时渲染算法流程
//      - 键盘控制：切换用例、扫描候选耳、单步剪耳、自动播放、重置用例
//      - 绘制：剩余多边形、已生成三角形、当前候选耳

// 键盘交互事件：
// - Left / PageUp：上一个用例
// - Right / PageDown：下一个用例
// - R：重置当前用例
// - N / P：移动“候选顶点”（只扫描，不剪耳）
// - C：如果当前候选是耳，则做一次剪耳（单步剪耳）
// - Space：自动寻找下一个耳并做一次剪耳（单步演示）
// - A：自动播放开关（每 ~350ms 做一次剪耳）
// - Esc：退出
#include <SFML/Graphics.hpp>

#include "alg/ear-clipping.hpp"
#include "alg/polygon.hpp"
#include "util/dataset_io.hpp"

#include <algorithm>
#include <array>
#include <exception>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// -------------------- 可视化工具：视图变换 --------------------
struct ViewTransform {
    double minX = 0.0;
    double minY = 0.0;
    double maxX = 1.0;
    double maxY = 1.0;
    float pad = 40.0f;
    float scale = 1.0f;
    sf::Vector2f origin = {0.0f, 0.0f};
    bool flipY = true;
};

static ViewTransform computeTransform(const std::vector<Vec2>& pts,
                                      const sf::Vector2u& windowSize) {
    /*
     * @brief: 计算世界坐标映射到屏幕坐标的线性缩放/平移参数
     * @method:
     * - 对输入的顶点集计算包围盒（min/max）
     * - 计算缩放比例：scale = min(sx, sy)
     * - 预留渲染边距，避免顶点渲染在窗口边缘
     *
     * @param: pts
     * 用于估计包围盒的顶点集（通常包含剩余多边形与已生成三角形的顶点）
     *         windowSize 窗口大小
     * @return: 视图变换参数
     */
    ViewTransform t;
    if (pts.empty())
        return t;
    // 计算包围盒
    double minX = pts[0].x, maxX = pts[0].x;
    double minY = pts[0].y, maxY = pts[0].y;
    for (auto& p : pts) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    // 防止所有顶点共线或相同导致的除以 0 行为
    double dx = std::max(1e-12, maxX - minX);
    double dy = std::max(1e-12, maxY - minY);

    float availW = static_cast<float>(windowSize.x) - 2.0f * t.pad;
    float availH = static_cast<float>(windowSize.y) - 2.0f * t.pad;
    // 窗口被拉得很小时，availW/availH 可能为负，导致渲染缩放异常
    availW = std::max(1.0f, availW);
    availH = std::max(1.0f, availH);
    float sx = availW / static_cast<float>(dx);
    float sy = availH / static_cast<float>(dy);
    t.scale = std::max(0.01f, std::min(sx, sy));

    t.minX = minX;
    t.minY = minY;
    t.maxX = maxX;
    t.maxY = maxY;

    // 将原点映射到 (pad, pad) 位置，防止顶点渲染在窗口左侧和下侧边缘
    t.origin = {t.pad, t.pad};
    return t;
}

static sf::Vector2f toScreen(const Vec2& p,
                             const ViewTransform& t,
                             const sf::Vector2u& windowSize) {
    /*
     * @brief: 将顶点的世界坐标映射到屏幕像素坐标
     * @method:
     * - 先做平移和缩放
     * - 若 flipY=true，则把 y 轴翻转，使坐标系的 y 轴正方向指向屏幕上方
     *
     * @param: p 顶点的世界坐标
     *         t 视图变换参数
     *         windowSize 窗口大小
     * @return: 屏幕坐标点
     */
    float x = static_cast<float>(p.x - t.minX) * t.scale + t.origin.x;
    float y = static_cast<float>(p.y - t.minY) * t.scale + t.origin.y;
    if (t.flipY) {
        // 让坐标系的 y 轴正方向指向屏幕上方
        float top = t.origin.y;
        float bottom = static_cast<float>(windowSize.y) - t.pad;
        if (bottom < top + 1.0f)
            bottom = top + 1.0f;
        float height = bottom - top;
        y = top + (height - (y - top));
    }
    return {x, y};
}

// -------------------- EarClipping 可视化状态机 --------------------
struct CutTriangle {
    Vec2 a;
    Vec2 b;
    Vec2 c;
};

struct VisualState {
    std::vector<Vec2> poly;  // 预处理后的当前多边形顶点集
    std::vector<int> idx;    // 多边形顶点集对应的索引表（映射到原始输入顶点集）

    // 已经生成的三角形（世界坐标）
    std::vector<CutTriangle> triangles;

    int curr = 0;  // 当前候选顶点
    bool candidateIsEar = false;
    bool done = false;
    bool valid = true;
    std::string error;

    double eps = 1e-9;
};

static void refreshCandidate(VisualState& st) {
    /*
     * @brief: 更新当前候选顶点“是否为耳”判定结果
     * @method:
     * - 若状态已结束/无效，则不更新
     * - 对 curr 做取模归一化，确保在 [0, n) 范围内
     * - 调用耳判断函数判断当前候选顶点是否为耳
     *
     * @param: st 可视化状态
     */
    st.candidateIsEar = false;
    if (!st.valid || st.done)
        return;
    if (st.poly.size() < 3) {
        st.done = true;
        return;
    }
    // 注意无符号整数 size_t 与 int 运算时，后者会转换为前者，谨防负数情况！
    int n = static_cast<int>(st.poly.size());
    st.curr = (st.curr % n + n) % n;

    int prev = (st.curr - 1 + n) % n;
    int post = (st.curr + 1) % n;
    st.candidateIsEar = isEar(prev, st.curr, post, st.poly, st.eps);
}

static VisualState buildInitialState(const DatasetCase& input, double eps) {
    /*
     * @brief: 根据输入的用例，初始化对应的 EarClipping 可视化状态机
     * @method:
     * - 拷贝输入点集
     * - 建立索引表映射（保持与原始输入索引一致的语义）
     * - 做顶点集预处理：rmDuplicatesWithIdx / ensureCCW / isSimplePoly
     * - 若输入非法，则标记 valid=false，并记录错误信息 error
     *
     * @param: input 一个数据集用例（包含原始点集）
     *         eps 浮点数比较误差
     * @return: 初始化完成的可视化状态机
     */
    // 基础初始化
    VisualState st;
    st.eps = eps;
    st.valid = true;
    st.done = false;
    st.error.clear();
    st.triangles.clear();
    // 顶点集预处理
    st.poly = input.points;
    st.idx.clear();
    st.idx.reserve(st.poly.size());
    for (int i = 0; i < st.poly.size(); i++)
        st.idx.push_back(i);

    try {
        rmDuplicatesWithIdx(st.poly, st.idx, st.eps);
        if (st.poly.size() < 3)
            throw std::invalid_argument("输入点集无法构成多边形：顶点数小于3");
        if (ensureCCW(st.poly, st.eps))
            std::reverse(st.idx.begin(), st.idx.end());
        if (!isSimplePoly(st.poly, st.eps))
            throw std::invalid_argument("输入点集无法构成简单多边形");
        st.curr = 0;
        refreshCandidate(st);
    } catch (std::exception& e) {
        st.valid = false;
        st.error = e.what();
        st.done = true;
    }
    return st;
}

static void moveCandidateNext(VisualState& st, int delta) {
    /*
     * @brief: 移动候选顶点（只扫描，不剪耳）
     * @method: curr += delta，然后调用 refreshCandidate()
     *
     * @param: st 可视化状态
     *         delta 移动步数
     */
    if (!st.valid || st.done)
        return;
    if (st.poly.empty())
        return;
    st.curr = st.curr + delta;
    refreshCandidate(st);
}

static void cutIfEar(VisualState& st) {
    /*
     * @brief: 单步剪耳：若当前候选是耳，则做一次剪耳
     * @method:
     * - 若当前 (prev, curr, post)
     * 构成耳，则记录该三角形，并从多边形顶点集中删除当前顶点
     * - 若删除后剩 3 个顶点，则加入最后一个三角形并标记 done=true
     * - 顶点的更新策略：回到“被删除顶点的前一个顶点”，避免越界
     *
     * @param: st 可视化状态
     */
    if (!st.valid || st.done)
        return;
    if (st.poly.size() < 3) {
        st.done = true;
        return;
    }

    int n = static_cast<int>(st.poly.size());
    int prev = (st.curr - 1 + n) % n;
    int post = (st.curr + 1) % n;

    if (!isEar(prev, st.curr, post, st.poly, st.eps)) {
        refreshCandidate(st);
        return;
    }

    // 记录一个三角形（世界坐标）
    CutTriangle triangle;
    triangle.a = st.poly[prev];
    triangle.b = st.poly[st.curr];
    triangle.c = st.poly[post];
    st.triangles.push_back(triangle);

    // 剪掉 curr 顶点
    st.poly.erase(st.poly.begin() + st.curr);
    st.idx.erase(st.idx.begin() + st.curr);

    if (st.poly.size() == 3) {
        // 最后一个三角形直接加入
        CutTriangle last;
        last.a = st.poly[0];
        last.b = st.poly[1];
        last.c = st.poly[2];
        st.triangles.push_back(last);
        st.done = true;
        return;
    }

    // 下一次从“被删处顶点的前一个顶点”继续
    st.curr = (st.curr - 1 + static_cast<int>(st.poly.size())) %
              static_cast<int>(st.poly.size());
    refreshCandidate(st);
}

static void findAndCutNextEar(VisualState& st) {
    /*
     * @brief: 单步演示：从当前顶点开始寻找下一个耳，并做一次剪耳
     * @method:
     * - 最多尝试 n 次，避免死循环
     * - 找到耳就剪下，并返回
     * - 若 n 次都找不到耳，说明出现退化/数值问题，标记 valid=false 并结束
     *
     * @param: st 可视化状态
     */
    if (!st.valid || st.done)
        return;
    if (st.poly.size() < 3) {
        st.done = true;
        return;
    }

    // 最多尝试寻找 n 次耳，若找不到则说明出现退化/数值问题
    for (int timer = 0; timer < st.poly.size(); timer++) {
        refreshCandidate(st);
        if (st.candidateIsEar) {
            cutIfEar(st);
            return;
        }
        st.curr = (st.curr + 1) % st.poly.size();
    }

    st.valid = false;
    st.error =
        "找不到耳：剩余不可三角化顶点数 n=" + std::to_string(st.poly.size());
    st.done = true;
}

static bool autoPlayStep(VisualState& st,
                         bool& holdingGreen,
                         const sf::Time elapsed,
                         const sf::Time scanInterval,
                         const sf::Time greenHoldInterval) {
    /*
     * @brief: 自动播放的步进函数
     * @method:
     * - 若当前不是耳（“红色耳”）：每 scanInterval 移动当前顶点（按下 N 键）
     * - 若当前是耳：进入“绿色耳”展示状态，等待 greenHoldInterval 后立刻剪耳
     *
     * @param: st 可视化状态
     *         holdingGreen 是否处于“绿色耳”展示计时状态
     *         elapsed 当前已计时的时间
     *         scanInterval “红色耳”扫描步进间隔
     *         greenHoldInterval “绿色耳”展示时长
     * @return: 本次是否发生了动作（移动/进入展示/剪耳）
     */
    if (!st.valid || st.done)
        return false;

    refreshCandidate(st);
    if (!st.valid || st.done)
        return false;

    // “绿色耳”展示状态：计时结束就立刻剪耳
    if (holdingGreen) {
        if (!st.candidateIsEar) {
            // 理论上不会发生，防御性处理
            holdingGreen = false;
            return true;
        }
        if (elapsed >= greenHoldInterval) {
            cutIfEar(st);
            holdingGreen = false;
            return true;
        }
        return false;
    }

    // 非“绿色耳”展示状态：“红色耳”就按间隔移动；“绿色耳”就进入展示状态
    if (st.candidateIsEar) {
        holdingGreen = true;
        return true;  // 进入展示状态，需要重置计时开始计“绿色耳”展示时长
    }

    if (elapsed >= scanInterval) {
        moveCandidateNext(st, +1);
        return true;
    }

    return false;
}

// 绘制
static void drawPolygon(sf::RenderWindow& window,
                        const std::vector<Vec2>& poly,
                        const ViewTransform& tf,
                        const sf::Color& lineColor,
                        const sf::Color& pointFill,
                        const sf::Color& pointOutline) {
    /*
     * @brief: 绘制多边形（闭合折线 + 顶点）
     * @method:
     * - 使用 sf::VertexArray(LineStrip) 画边界
     * - 使用 sf::CircleShape 画顶点
     *
     * @param: window 渲染窗口
     *         poly 多边形顶点（按顺序）
     *         tf 视图变换
     *         lineColor 边的颜色
     *         pointFill 顶点的填充色
     *         pointOutline 顶点的描边色
     */
    if (poly.size() < 2)
        return;
    // 边
    sf::VertexArray lines(sf::PrimitiveType::LineStrip, poly.size() + 1);
    for (int i = 0; i < poly.size(); i++) {
        lines[i].position = toScreen(poly[i], tf, window.getSize());
        lines[i].color = lineColor;
    }
    lines[poly.size()].position = toScreen(poly[0], tf, window.getSize());
    lines[poly.size()].color = lineColor;
    window.draw(lines);
    // 点
    sf::CircleShape dot(4.0f);
    dot.setFillColor(pointFill);
    dot.setOutlineColor(pointOutline);
    dot.setOutlineThickness(1.0f);
    for (auto& p : poly) {
        sf::Vector2f s = toScreen(p, tf, window.getSize());
        dot.setPosition({s.x - 4.0f, s.y - 4.0f});
        window.draw(dot);
    }
}

static void drawTriangleFilled(sf::RenderWindow& window,
                               const CutTriangle& triangle,
                               const ViewTransform& tf,
                               const sf::Color& fill,
                               const sf::Color& outline) {
    /*
     * @brief: 绘制一个填充三角形，用于显示已剪出的三角形或当前候选耳
     * @method: 使用 sf::ConvexShape(3) 设置三个顶点并填充，但不使用
     * outlineThickness 画边，而是用 1px 的线段画边，避免顶点处出现“尖刺”
     *
     * @param: window 渲染窗口
     *         triangle 三角形（世界坐标）
     *         tf 视图变换
     *         fill 填充色（可用透明度做叠加效果）
     *         outline 描边色
     */
    sf::Vector2f a = toScreen(triangle.a, tf, window.getSize());
    sf::Vector2f b = toScreen(triangle.b, tf, window.getSize());
    sf::Vector2f c = toScreen(triangle.c, tf, window.getSize());

    sf::ConvexShape shape(3);
    shape.setPoint(0, a);
    shape.setPoint(1, b);
    shape.setPoint(2, c);
    shape.setFillColor(fill);
    shape.setOutlineThickness(0.0f);
    window.draw(shape);

    sf::VertexArray edges(sf::PrimitiveType::LineStrip, 4);
    edges[0].position = a;
    edges[1].position = b;
    edges[2].position = c;
    edges[3].position = a;
    for (std::size_t i = 0; i < edges.getVertexCount(); i++)
        edges[i].color = outline;
    window.draw(edges);
}

static void drawCandidateEar(sf::RenderWindow& window,
                             const VisualState& st,
                             const ViewTransform& tf) {
    /*
     * @brief: 绘制当前候选耳的高亮区域
     * @method:
     * - 取 (prev, curr, post) 组成候选三角形
     * - 根据当前顶点的耳判断结果选择不同颜色：耳=绿色；非耳=红色
     *
     * @param: window 渲染窗口
     *         st 当前可视化状态
     *         tf 视图变换
     */
    if (!st.valid || st.done)
        return;
    if (st.poly.size() < 3)
        return;

    int n = static_cast<int>(st.poly.size());
    int prev = (st.curr - 1 + n) % n;
    int post = (st.curr + 1) % n;

    CutTriangle triangle;
    triangle.a = st.poly[prev];
    triangle.b = st.poly[st.curr];
    triangle.c = st.poly[post];

    sf::Color ok = sf::Color(0, 180, 0, 60);
    sf::Color bad = sf::Color(220, 50, 50, 40);
    sf::Color fill = st.candidateIsEar ? ok : bad;
    sf::Color outline =
        st.candidateIsEar ? sf::Color(0, 120, 0) : sf::Color(180, 0, 0);
    drawTriangleFilled(window, triangle, tf, fill, outline);
}

static void updateWindowTitle(sf::RenderWindow& window,
                              const std::string& datasetPath,
                              int caseIndex,
                              int caseCount,
                              const VisualState& st,
                              bool autoPlay) {
    /*
     * @brief: 更新窗口标题，展示当前状态
     * @method: 拼接一行字符串，包含用例、剩余顶点数、已生成三角形数等
     *
     * @param: window 渲染窗口
     *         datasetPath 数据集文件路径
     *         caseIndex 当前用例下标
     *         caseCount 用例总数
     *         st 当前可视化状态
     *         autoPlay 是否处于自动播放
     */
    std::string title = "EarClipping Visualizer | ";
    title += datasetPath;
    title += " | CASE ";
    title += std::to_string(caseIndex + 1);
    title += "/";
    title += std::to_string(caseCount);
    title += " | remain=";
    title += std::to_string(st.poly.size());
    title += " | triangles=";
    title += std::to_string(st.triangles.size());
    title += " | cand=";
    title += std::to_string(st.curr);
    title += (st.candidateIsEar ? "(EAR)" : "(no)");
    title += autoPlay ? " | AUTO" : "";
    if (!st.valid)
        title += " | ERROR";
    else if (st.done)
        title += " | DONE";
    window.setTitle(title);
}

int main(int argc, char** argv) {
    /*
     * @brief: 可视化主程序：创建窗口并可视化 EarClipping 的全过程
     * @method:
     * 1) 读取数据集文件
     * 2) 创建 SFML 窗口与主循环
     * 3) 在事件循环中响应键盘事件：切换用例 / 重置当前用例状态 / 单步演示 /
     * 自动播放
     * 4) 每一帧根据当前状态绘制：已生成三角形、候选耳、剩余多边形
     *
     * @input: 数据集文件（可包含多个用例）
     * @output: SFML 渲染结果
     */
    // 数据集路径：默认为 ./data/triangulate.txt，也允许从命令行指定
    std::string datasetPath = (argc >= 2)
                                  ? std::string(argv[1])
                                  : std::string("./data/triangulate.txt");
    std::vector<DatasetCase> cases;
    try {
        cases = loadDatasetCases(datasetPath);
    } catch (std::exception& e) {
        std::cerr << "加载数据集失败：" << e.what() << std::endl;
        return 1;
    }
    if (cases.empty()) {
        std::cerr << "数据集为空：" << datasetPath << std::endl;
        return 2;
    }
    // 初始化窗口
    sf::RenderWindow window(sf::VideoMode({1000u, 1000u}),
                            "EarClipping Visualizer");
    window.setFramerateLimit(60);

    const double eps = 1e-9;
    int caseIndex = 0;
    VisualState st = buildInitialState(cases[caseIndex], eps);
    bool autoPlay = false;
    bool autoHoldingGreen = false;
    sf::Clock autoClock;
    sf::Time autoScanInterval = sf::milliseconds(1000);
    sf::Time autoGreenHoldInterval = sf::milliseconds(1000);
    // 开始一边进行三角化一边绘制
    while (window.isOpen()) {
        // 事件
        while (std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            // 处理窗口大小变化：重置 View，避免画面被拉伸/裁切
            if (auto* resized = event->getIf<sf::Event::Resized>()) {
                const auto sz = resized->size;
                sf::View view(sf::FloatRect(
                    {0.0f, 0.0f},
                    {static_cast<float>(sz.x), static_cast<float>(sz.y)}));
                window.setView(view);
            }

            // 键盘响应事件
            if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    // 切换用例
                    case sf::Keyboard::Key::Left:
                    case sf::Keyboard::Key::PageUp: {
                        caseIndex =
                            (caseIndex - 1 + static_cast<int>(cases.size())) %
                            static_cast<int>(cases.size());
                        st = buildInitialState(cases[caseIndex], eps);
                        autoPlay = false;
                        autoHoldingGreen = false;
                        autoClock.restart();
                        break;
                    }
                    case sf::Keyboard::Key::Right:
                    case sf::Keyboard::Key::PageDown: {
                        caseIndex = (caseIndex + 1) % cases.size();
                        st = buildInitialState(cases[caseIndex], eps);
                        autoPlay = false;
                        autoHoldingGreen = false;
                        autoClock.restart();
                        break;
                    }
                    // 重置当前用例
                    case sf::Keyboard::Key::R: {
                        st = buildInitialState(cases[caseIndex], eps);
                        autoPlay = false;
                        autoHoldingGreen = false;
                        autoClock.restart();
                        break;
                    }
                    // 扫描候选顶点（仅移动当前顶点，不做剪耳）
                    case sf::Keyboard::Key::N: {
                        moveCandidateNext(st, +1);
                        break;
                    }
                    case sf::Keyboard::Key::P: {
                        moveCandidateNext(st, -1);
                        break;
                    }
                    // 单步演示：如果当前候选是耳，则做一次剪耳，否则不动
                    case sf::Keyboard::Key::C: {
                        cutIfEar(st);
                        break;
                    }
                    // 自动寻找下一个耳并做一次剪耳
                    case sf::Keyboard::Key::Space: {
                        findAndCutNextEar(st);
                        autoHoldingGreen = false;
                        break;
                    }
                    // 自动播放开关
                    case sf::Keyboard::Key::A: {
                        autoPlay = !autoPlay;
                        autoHoldingGreen = false;
                        autoClock.restart();
                        break;
                    }
                    // 退出
                    case sf::Keyboard::Key::Escape: {
                        window.close();
                        break;
                    }
                    default:
                        break;
                }
            }
        }
        // 自动播放：按固定间隔扫描；遇到“绿色耳”则展示一段时间后立刻剪耳
        if (autoPlay && st.valid && !st.done) {
            sf::Time elapsed = autoClock.getElapsedTime();
            if (autoPlayStep(st, autoHoldingGreen, elapsed, autoScanInterval,
                             autoGreenHoldInterval)) {
                autoClock.restart();
            }
        }

        // 用剩余多边形和已剪切的三角形一起估计包围盒，避免渲染结果越剪越偏
        std::vector<Vec2> bboxPts = st.poly;
        bboxPts.reserve(bboxPts.size() + st.triangles.size() * 3);
        for (auto& triangle : st.triangles) {
            bboxPts.push_back(triangle.a);
            bboxPts.push_back(triangle.b);
            bboxPts.push_back(triangle.c);
        }
        ViewTransform tf = computeTransform(bboxPts, window.getSize());

        updateWindowTitle(window, datasetPath, caseIndex, cases.size(), st,
                          autoPlay);

        // 绘制
        window.clear(sf::Color::White);

        // 已生成三角形（半透明）
        for (auto& triangle : st.triangles) {
            drawTriangleFilled(window, triangle, tf,
                               sf::Color(80, 120, 220, 50),
                               sf::Color(80, 120, 220, 90));
        }

        // 当前候选耳高亮
        drawCandidateEar(window, st, tf);

        // 剩余多边形
        sf::Color polyLine = st.valid ? sf::Color::Black : sf::Color(180, 0, 0);
        drawPolygon(window, st.poly, tf, polyLine, sf::Color(30, 90, 220),
                    sf::Color::Black);

        window.display();
    }

    return 0;
}
