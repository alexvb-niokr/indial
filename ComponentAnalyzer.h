#pragma once

#include <cstdint>
#include <vector>

// Координаты и геометрия одного связного компонента.
struct ComponentInfo
{
    int id = -1;
    int minX = 0;
    int minY = 0;
    int maxX = -1;
    int maxY = -1;
    int width = 0;
    int height = 0;
    int pixelCount = 0;

    double centerX = 0.0;
    double centerY = 0.0;
};

struct ComponentAnalysis
{
    int width = 0;
    int height = 0;

    // Для каждого пикселя: -1 — фон, иначе индекс компонента в components.
    std::vector<int> labels;
    std::vector<ComponentInfo> components;
};

class ComponentAnalyzer
{
public:
    // foreground: ненулевое значение означает пиксель объекта (чёрный штрих).
    // Размер массива должен быть width * height.
    static ComponentAnalysis analyze(
        int width,
        int height,
        const std::vector<std::uint8_t>& foreground);
};
