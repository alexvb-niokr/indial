#include "LabelAssigner.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    double pointToCurveScore(const CurvePoint& p, const Curve& curve)
    {
        if (curve.points.empty()) return std::numeric_limits<double>::max();
        if (curve.points.size() == 1)
            return std::hypot(p.x - curve.points[0].x, p.y - curve.points[0].y);

        double best = std::numeric_limits<double>::max();
        constexpr double extensionPenalty = 0.15;
        for (std::size_t i = 1; i < curve.points.size(); ++i)
        {
            const auto& a = curve.points[i - 1];
            const auto& b = curve.points[i];
            const double dx = b.x - a.x, dy = b.y - a.y;
            const double len2 = dx * dx + dy * dy;
            if (len2 < 1e-9) continue;
            const double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2;
            const double px = a.x + t * dx, py = a.y + t * dy;
            const double perpendicular = std::hypot(p.x - px, p.y - py);
            const double outside = t < 0.0 ? -t : (t > 1.0 ? t - 1.0 : 0.0);
            const double alongPenalty = outside * std::sqrt(len2) * extensionPenalty;
            best = std::min(best, std::hypot(perpendicular, alongPenalty));
        }
        return best;
    }

    double distanceToCurve(const TextGroup& group, const Curve& curve)
    {
        // Оцениваем связь по четырём углам и центру прямоугольника надписи.
        // Продолжение касательной за конец кривой учитывается с небольшим штрафом:
        // это позволяет привязывать подписи, стоящие справа от окончания линии.
        const CurvePoint probes[] = {
            { static_cast<double>(group.minX), static_cast<double>(group.minY) },
            { static_cast<double>(group.maxX), static_cast<double>(group.minY) },
            { static_cast<double>(group.minX), static_cast<double>(group.maxY) },
            { static_cast<double>(group.maxX), static_cast<double>(group.maxY) },
            { (group.minX + group.maxX) / 2.0, (group.minY + group.maxY) / 2.0 }
        };
        double best = std::numeric_limits<double>::max();
        for (const auto& p : probes)
            best = std::min(best, pointToCurveScore(p, curve));
        return best;
    }
}

LabelAssignmentResult LabelAssigner::assign(
    const std::vector<TextGroup>& textGroups,
    std::vector<Curve>& curves,
    double estimatedGlyphHeight,
    const LabelAssignmentOptions& options)
{
    LabelAssignmentResult result;
    for (auto& curve : curves) curve.textGroupIds.clear();

    if (curves.empty())
    {
        for (const auto& g : textGroups)
            result.assignments.push_back({ g.id, -1, 0.0, 0.0, false });
        return result;
    }

    const double glyphHeight = std::max(1.0, estimatedGlyphHeight);
    const double maxDistance = glyphHeight * options.maxDistanceInGlyphHeights;
    const double ambiguityMargin = glyphHeight * options.ambiguityMarginInGlyphHeights;

    for (const auto& group : textGroups)
    {
        std::vector<std::pair<double, int>> ranked;
        ranked.reserve(curves.size());
        for (const auto& curve : curves)
            ranked.emplace_back(distanceToCurve(group, curve), curve.id);
        std::sort(ranked.begin(), ranked.end());

        LabelAssignment a;
        a.textGroupId = group.id;
        a.distance = ranked.front().first;
        a.secondBestDistance = ranked.size() > 1 ? ranked[1].first : std::numeric_limits<double>::max();

        if (a.distance <= maxDistance)
        {
            a.ambiguous = ranked.size() > 1 &&
                (a.secondBestDistance - a.distance) < ambiguityMargin;
            if (!a.ambiguous)
            {
                a.curveId = ranked.front().second;
                auto it = std::find_if(curves.begin(), curves.end(), [&](const Curve& c) { return c.id == a.curveId; });
                if (it != curves.end()) it->textGroupIds.push_back(group.id);
            }
        }
        result.assignments.push_back(a);
    }
    return result;
}
