// SFML 可视化示例
#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <iostream>

int main() {
    // 创建窗口
    sf::RenderWindow window(sf::VideoMode({800u, 600u}), "Random Points");
    window.setFramerateLimit(60); // 限制帧率
    
    // 生成随机点集
    std::vector<sf::Vector2f> points;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(20.0f, 780.0f); // 点不会太靠近边缘
    
    // 生成 1000 个随机点
    for (int i = 0; i < 1000; ++i) {
        points.push_back(sf::Vector2f(dis(gen), dis(gen)));
    }
    
    // 主循环
    while (window.isOpen()) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }
        
        window.clear(sf::Color::White);
        
        // 绘制所有点
        sf::CircleShape point(3.0f);
        point.setFillColor(sf::Color::Blue);
        point.setOutlineColor(sf::Color::Black);
        point.setOutlineThickness(1.0f);
        
        for (const auto& p : points) {
            point.setPosition(sf::Vector2f(p.x - 3.0f, p.y - 3.0f)); // 调整中心点
            window.draw(point);
        }
        
        window.display();
    }
    
    return 0;
}