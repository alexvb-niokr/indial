#pragma once

#include "ComponentAnalyzer.h"
#include "TextGrouper.h"

#include <vector>

struct CurvePoint
{
    double x = 0.0;
    double y = 0.0;
};

struct Curve
{
    int id = -1;
    int sourceComponentId = -1;
    std::vector<CurvePoint> points;
    std::vector<int> textGroupIds;
};

struct CurveExtractionOptions
{
    // Шаг разбиения компонента на участки вдоль главной оси, пиксели.
    double sampleStep = 3.0;
    // Минимум точек в полученной осевой линии.
    int minCurvePoints = 2;
};

class CurveExtractor
{
public:
    static std::vector<Curve> extract(
        const ComponentAnalysis& analysis,
        const std::vector<int>& lineComponentIds,
        const CurveExtractionOptions& options = {});
};
