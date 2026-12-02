#include "ComponentAnalyzer.h"

#include <algorithm>
#include <array>
#include <queue>
#include <stdexcept>

ComponentAnalysis ComponentAnalyzer::analyze(
    int width,
    int height,
    const std::vector<std::uint8_t>& foreground)
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Размеры изображения должны быть положительными");

    const auto expected = static_cast<std::size_t>(width) *
                          static_cast<std::size_t>(height);
    if (foreground.size() != expected)
        throw std::invalid_argument("Размер foreground не равен width * height");

    ComponentAnalysis result;
    result.width = width;
    result.height = height;
    result.labels.assign(expected, -1);

    constexpr std::array<int, 8> dx = { -1, 0, 1, -1, 1, -1, 0, 1 };
    constexpr std::array<int, 8> dy = { -1, -1, -1, 0, 0, 1, 1, 1 };

    std::queue<int> queue;

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            const int start = y * width + x;
            if (!foreground[static_cast<std::size_t>(start)] ||
                result.labels[static_cast<std::size_t>(start)] != -1)
                continue;

            const int componentId = static_cast<int>(result.components.size());
            ComponentInfo component;
            component.id = componentId;
            component.minX = component.maxX = x;
            component.minY = component.maxY = y;

            result.labels[static_cast<std::size_t>(start)] = componentId;
            queue.push(start);

            while (!queue.empty())
            {
                const int index = queue.front();
                queue.pop();
                const int px = index % width;
                const int py = index / width;

                ++component.pixelCount;
                component.minX = std::min(component.minX, px);
                component.maxX = std::max(component.maxX, px);
                component.minY = std::min(component.minY, py);
                component.maxY = std::max(component.maxY, py);

                for (std::size_t k = 0; k < dx.size(); ++k)
                {
                    const int nx = px + dx[k];
                    const int ny = py + dy[k];
                    if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                        continue;

                    const int ni = ny * width + nx;
                    const auto npos = static_cast<std::size_t>(ni);
                    if (!foreground[npos] || result.labels[npos] != -1)
                        continue;

                    result.labels[npos] = componentId;
                    queue.push(ni);
                }
            }

            component.width = component.maxX - component.minX + 1;
            component.height = component.maxY - component.minY + 1;
            component.centerX = (component.minX + component.maxX) / 2.0;
            component.centerY = (component.minY + component.maxY) / 2.0;
            result.components.push_back(component);
        }
    }

    return result;
}
