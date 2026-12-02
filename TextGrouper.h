#pragma once

#include "ComponentAnalyzer.h"

#include <vector>

struct TextGroup
{
    int id = -1;
    int rowId = -1;
    std::vector<int> componentIds;

    int minX = 0;
    int minY = 0;
    int maxX = -1;
    int maxY = -1;
    int width = 0;
    int height = 0;
};

struct TextGroupingOptions
{
    // Максимальная разница вертикальных центров компонентов,
    // выраженная в долях типичной высоты символа.
    double rowCenterTolerance = 0.58;

    // Разрыв больше этого множителя типичной высоты символа
    // начинает новую надпись внутри той же строки.
    double wordGapFactor = 1.25;

    // Маленькие компоненты (например, точка) не участвуют
    // в оценке типичной высоты, но могут войти в группу.
    double smallComponentHeightFactor = 0.45;
};

struct TextGroupingResult
{
    std::vector<TextGroup> groups;
    std::vector<int> lineComponentIds;
    std::vector<int> unassignedComponentIds;
    double estimatedGlyphHeight = 0.0;
    double estimatedWordGap = 0.0;
};

class TextGrouper
{
public:
    static TextGroupingResult group(
        const ComponentAnalysis& analysis,
        const TextGroupingOptions& options = {});
};
