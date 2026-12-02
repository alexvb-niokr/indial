#include "TextGrouper.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

namespace
{
    double median(std::vector<double> values)
    {
        if (values.empty()) return 0.0;
        std::sort(values.begin(), values.end());
        const std::size_t n = values.size();
        if (n % 2) return values[n / 2];
        return (values[n / 2 - 1] + values[n / 2]) / 2.0;
    }

    bool isLongLineCandidate(const ComponentInfo& c)
    {
        // Быстрый фильтр для почти горизонтальных протяжённых линий.
        const bool horizontal =
            c.width >= 8 * std::max(1, c.height) &&
            c.width >= 40 && c.height <= 24;

        // Дополнительный фильтр для плавных/наклонных/дугообразных
        // непрерывных штрихов: длинный компонент с малой заполненностью
        // ограничивающего прямоугольника обычно является линией, а не символом.
        const double boxArea = static_cast<double>(std::max(1, c.width)) *
                               static_cast<double>(std::max(1, c.height));
        const double fillRatio = c.pixelCount / boxArea;
        const bool thinExtendedStroke =
            std::max(c.width, c.height) >= 40 &&
            c.pixelCount >= 50 &&
            fillRatio <= 0.16;

        return horizontal || thinExtendedStroke;
    }

    struct Row
    {
        int id = -1;
        std::vector<int> ids;
        double centerY = 0.0;
        double typicalHeight = 0.0;
    };
}

TextGroupingResult TextGrouper::group(
    const ComponentAnalysis& analysis,
    const TextGroupingOptions& options)
{
    TextGroupingResult result;
    if (analysis.width <= 0 || analysis.height <= 0)
        return result;

    std::vector<int> textIds;
    std::vector<double> normalHeights;

    for (const auto& c : analysis.components)
    {
        if (isLongLineCandidate(c))
        {
            result.lineComponentIds.push_back(c.id);
            continue;
        }

        textIds.push_back(c.id);
        if (c.height >= 5)
            normalHeights.push_back(static_cast<double>(c.height));
    }

    result.estimatedGlyphHeight = median(normalHeights);
    if (result.estimatedGlyphHeight <= 0.0)
        return result;

    result.estimatedWordGap =
        result.estimatedGlyphHeight * options.wordGapFactor;

    // Сначала строим строки по вертикальному положению.
    // Сортировка по центру Y делает результат детерминированным.
    std::sort(textIds.begin(), textIds.end(), [&](int a, int b)
    {
        const auto& ca = analysis.components[static_cast<std::size_t>(a)];
        const auto& cb = analysis.components[static_cast<std::size_t>(b)];
        if (ca.centerY != cb.centerY) return ca.centerY < cb.centerY;
        return ca.minX < cb.minX;
    });

    std::vector<Row> rows;
    for (int id : textIds)
    {
        const auto& c = analysis.components[static_cast<std::size_t>(id)];
        int bestRow = -1;
        double bestDistance = 1e30;

        for (std::size_t ri = 0; ri < rows.size(); ++ri)
        {
            const double rowHeight = std::max(
                result.estimatedGlyphHeight,
                rows[ri].typicalHeight);
            const double tolerance = rowHeight * options.rowCenterTolerance;
            const double distance = std::abs(c.centerY - rows[ri].centerY);

            // Учитываем и вертикальное перекрытие: это помогает
            // присоединить десятичную точку к строке символов.
            bool overlaps = c.minY <= rows[ri].centerY + rowHeight * 0.45 &&
                            c.maxY >= rows[ri].centerY - rowHeight * 0.45;
            if ((distance <= tolerance || overlaps) && distance < bestDistance)
            {
                bestDistance = distance;
                bestRow = static_cast<int>(ri);
            }
        }

        if (bestRow < 0)
        {
            Row row;
            row.id = static_cast<int>(rows.size());
            row.ids.push_back(id);
            row.centerY = c.centerY;
            row.typicalHeight = c.height;
            rows.push_back(std::move(row));
        }
        else
        {
            Row& row = rows[static_cast<std::size_t>(bestRow)];
            row.ids.push_back(id);
            // Центр строки оцениваем по компонентам нормальной высоты,
            // чтобы маленькая точка не смещала строку.
            if (c.height >= result.estimatedGlyphHeight * options.smallComponentHeightFactor)
            {
                const int count = static_cast<int>(std::count_if(
                    row.ids.begin(), row.ids.end(), [&](int existingId)
                    {
                        return analysis.components[static_cast<std::size_t>(existingId)].height >=
                               result.estimatedGlyphHeight * options.smallComponentHeightFactor;
                    }));
                row.centerY += (c.centerY - row.centerY) / std::max(1, count);
                row.typicalHeight = std::max(row.typicalHeight, static_cast<double>(c.height));
            }
        }
    }

    // В каждой строке сортируем компоненты слева направо и
    // разделяем надписи по существенно большим горизонтальным пробелам.
    for (auto& row : rows)
    {
        std::sort(row.ids.begin(), row.ids.end(), [&](int a, int b)
        {
            const auto& ca = analysis.components[static_cast<std::size_t>(a)];
            const auto& cb = analysis.components[static_cast<std::size_t>(b)];
            if (ca.minX != cb.minX) return ca.minX < cb.minX;
            return ca.minY < cb.minY;
        });

        std::vector<std::vector<int>> rowGroups;
        for (int id : row.ids)
        {
            const auto& c = analysis.components[static_cast<std::size_t>(id)];
            if (rowGroups.empty())
            {
                rowGroups.push_back({ id });
                continue;
            }

            auto& current = rowGroups.back();
            int currentRight = -1;
            for (int existingId : current)
                currentRight = std::max(
                    currentRight,
                    analysis.components[static_cast<std::size_t>(existingId)].maxX);

            const int gap = c.minX - currentRight - 1;
            if (gap > result.estimatedWordGap)
                rowGroups.push_back({ id });
            else
                current.push_back(id);
        }

        for (auto& ids : rowGroups)
        {
            TextGroup group;
            group.id = static_cast<int>(result.groups.size());
            group.rowId = row.id;
            group.componentIds = std::move(ids);
            group.minX = analysis.width;
            group.minY = analysis.height;
            group.maxX = -1;
            group.maxY = -1;

            for (int id : group.componentIds)
            {
                const auto& c = analysis.components[static_cast<std::size_t>(id)];
                group.minX = std::min(group.minX, c.minX);
                group.minY = std::min(group.minY, c.minY);
                group.maxX = std::max(group.maxX, c.maxX);
                group.maxY = std::max(group.maxY, c.maxY);
            }
            group.width = group.maxX - group.minX + 1;
            group.height = group.maxY - group.minY + 1;
            result.groups.push_back(std::move(group));
        }
    }

    // Упорядочиваем группы сверху вниз, затем слева направо и перенумеровываем.
    std::sort(result.groups.begin(), result.groups.end(), [](const TextGroup& a, const TextGroup& b)
    {
        if (a.minY != b.minY) return a.minY < b.minY;
        return a.minX < b.minX;
    });
    for (std::size_t i = 0; i < result.groups.size(); ++i)
        result.groups[i].id = static_cast<int>(i);

    return result;
}
