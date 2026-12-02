#include "CurveExtractor.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_set>

std::vector<Curve> CurveExtractor::extract(
    const ComponentAnalysis& analysis,
    const std::vector<int>& lineComponentIds,
    const CurveExtractionOptions& options)
{
    std::vector<Curve> curves;
    if (analysis.width <= 0 || analysis.height <= 0 || analysis.labels.empty())
        return curves;

    for (int componentId : lineComponentIds)
    {
        if (componentId < 0 || static_cast<std::size_t>(componentId) >= analysis.components.size())
            continue;

        std::vector<CurvePoint> pixels;
        for (int y = 0; y < analysis.height; ++y)
            for (int x = 0; x < analysis.width; ++x)
                if (analysis.labels[static_cast<std::size_t>(y) * analysis.width + x] == componentId)
                    pixels.push_back({ static_cast<double>(x), static_cast<double>(y) });

        if (pixels.size() < 2)
            continue;

        // Главная ось компонента (PCA 2D).
        double mx = 0.0, my = 0.0;
        for (const auto& p : pixels) { mx += p.x; my += p.y; }
        mx /= pixels.size(); my /= pixels.size();

        double xx = 0.0, xy = 0.0, yy = 0.0;
        for (const auto& p : pixels)
        {
            const double dx = p.x - mx, dy = p.y - my;
            xx += dx * dx; xy += dx * dy; yy += dy * dy;
        }
        const double angle = 0.5 * std::atan2(2.0 * xy, xx - yy);
        const double ux = std::cos(angle), uy = std::sin(angle);
        const double vx = -uy, vy = ux;

        struct Bin { double sumX = 0, sumY = 0; int count = 0; };
        double minT = std::numeric_limits<double>::max();
        double maxT = std::numeric_limits<double>::lowest();
        for (const auto& p : pixels)
        {
            const double t = (p.x - mx) * ux + (p.y - my) * uy;
            minT = std::min(minT, t); maxT = std::max(maxT, t);
        }
        const double step = std::max(1.0, options.sampleStep);
        const int binCount = std::max(1, static_cast<int>(std::ceil((maxT - minT + 1.0) / step)));
        std::vector<Bin> bins(static_cast<std::size_t>(binCount));
        for (const auto& p : pixels)
        {
            const double t = (p.x - mx) * ux + (p.y - my) * uy;
            int bi = std::clamp(static_cast<int>((t - minT) / step), 0, binCount - 1);
            bins[static_cast<std::size_t>(bi)].sumX += p.x;
            bins[static_cast<std::size_t>(bi)].sumY += p.y;
            ++bins[static_cast<std::size_t>(bi)].count;
        }

        Curve curve;
        curve.id = static_cast<int>(curves.size());
        curve.sourceComponentId = componentId;
        for (const auto& b : bins)
            if (b.count > 0)
                curve.points.push_back({ b.sumX / b.count, b.sumY / b.count });

        if (static_cast<int>(curve.points.size()) >= options.minCurvePoints)
            curves.push_back(std::move(curve));
    }
    return curves;
}
