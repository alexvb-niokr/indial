#include "AssociationVisualization.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace
{
    struct Color { std::uint8_t r, g, b; };

    constexpr std::array<Color, 8> curveColors{{
        {230, 45, 45}, {35, 110, 235}, {20, 170, 75}, {180, 70, 210},
        {0, 160, 190}, {230, 130, 20}, {130, 90, 40}, {210, 60, 130}
    }};

    void putPixel(std::vector<std::uint8_t>& pixels,
                  int width, int height, int x, int y, Color c)
    {
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 4;
        pixels[i] = c.r; pixels[i + 1] = c.g;
        pixels[i + 2] = c.b; pixels[i + 3] = 255;
    }

    void drawLine(std::vector<std::uint8_t>& pixels, int w, int h,
                  int x0, int y0, int x1, int y1, Color c, int thickness = 2)
    {
        int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        for (;;) {
            for (int oy = -thickness / 2; oy <= thickness / 2; ++oy)
                for (int ox = -thickness / 2; ox <= thickness / 2; ++ox)
                    putPixel(pixels, w, h, x0 + ox, y0 + oy, c);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    void drawRect(std::vector<std::uint8_t>& pixels, int w, int h,
                  const TextGroup& g, Color c)
    {
        const int x0 = g.minX - 3, y0 = g.minY - 3;
        const int x1 = g.maxX + 3, y1 = g.maxY + 3;
        drawLine(pixels, w, h, x0, y0, x1, y0, c, 2);
        drawLine(pixels, w, h, x1, y0, x1, y1, c, 2);
        drawLine(pixels, w, h, x1, y1, x0, y1, c, 2);
        drawLine(pixels, w, h, x0, y1, x0, y0, c, 2);
    }
}

std::vector<std::uint8_t> create_association_overlay(
    const BinaryImage& image,
    const std::vector<Curve>& curves,
    const std::vector<TextGroup>& groups,
    const LabelAssignmentResult& assignments)
{
    const int w = image.width(), h = image.height();
    if (w <= 0 || h <= 0) return {};

    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * h * 4);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto v = image.get(x, y) ? 0 : 255;
            const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 4;
            pixels[i] = pixels[i + 1] = pixels[i + 2] = v;
            pixels[i + 3] = 255;
        }
    }

    // Рисуем осевые линии кривых.
    for (const auto& curve : curves) {
        if (curve.points.size() < 2) continue;
        const Color c = curveColors[static_cast<std::size_t>(
            std::max(0, curve.id)) % curveColors.size()];
        for (std::size_t i = 1; i < curve.points.size(); ++i) {
            drawLine(pixels, w, h,
                static_cast<int>(std::lround(curve.points[i - 1].x)),
                static_cast<int>(std::lround(curve.points[i - 1].y)),
                static_cast<int>(std::lround(curve.points[i].x)),
                static_cast<int>(std::lround(curve.points[i].y)), c, 3);
        }
    }

    // Цвет рамки определяется итогом привязки: цвет кривой, оранжевый
    // для неоднозначности, пурпурный для отсутствующей привязки.
    for (const auto& a : assignments.assignments) {
        auto gi = std::find_if(groups.begin(), groups.end(),
            [&a](const TextGroup& g) { return g.id == a.textGroupId; });
        if (gi == groups.end()) continue;

        Color c{190, 40, 190};
        if (a.ambiguous) c = {255, 145, 0};
        else if (a.curveId >= 0) {
            auto ci = std::find_if(curves.begin(), curves.end(),
                [&a](const Curve& curve) { return curve.id == a.curveId; });
            if (ci != curves.end())
                c = curveColors[static_cast<std::size_t>(
                    std::max(0, ci->id)) % curveColors.size()];
        }
        drawRect(pixels, w, h, *gi, c);
    }

    return pixels;
}
