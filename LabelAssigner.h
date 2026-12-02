#pragma once

#include "CurveExtractor.h"
#include "TextGrouper.h"

#include <vector>

struct LabelAssignment
{
    int textGroupId = -1;
    int curveId = -1; // -1: не назначено
    double distance = 0.0;
    double secondBestDistance = 0.0;
    bool ambiguous = false;
};

struct LabelAssignmentOptions
{
    // Максимальная дистанция от границы надписи до кривой
    // в единицах типичной высоты символа.
    double maxDistanceInGlyphHeights = 8.0;
    // Если разница между двумя лучшими кандидатами меньше этого
    // множителя высоты символа, связь считается неоднозначной.
    double ambiguityMarginInGlyphHeights = 0.75;
};

struct LabelAssignmentResult
{
    std::vector<LabelAssignment> assignments;
};

class LabelAssigner
{
public:
    static LabelAssignmentResult assign(
        const std::vector<TextGroup>& textGroups,
        std::vector<Curve>& curves,
        double estimatedGlyphHeight,
        const LabelAssignmentOptions& options = {});
};
