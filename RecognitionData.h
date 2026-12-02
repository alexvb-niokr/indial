#pragma once

#include "ComponentAnalyzer.h"
#include "TextGrouper.h"
#include "CurveExtractor.h"
#include "LabelAssigner.h"

#include <cstdint>
#include <string>
#include <vector>

struct PixelPoint { int x = 0; int y = 0; };

// Плотная бинарная маска объекта в пределах его bounding box.
struct BinaryPatch {
    int width = 0;
    int height = 0;
    int originX = 0;
    int originY = 0;
    std::vector<std::uint8_t> pixels; // row-major, 1 = foreground
};

struct RecognitionComponent {
    int id = -1;                 // ID из ComponentAnalyzer
    ComponentInfo bounds;
    std::vector<PixelPoint> pixels;
    int textGroupId = -1;        // -1 для компонентов, не входящих в надписи
};

struct RecognitionText {
    int id = -1;                 // TextGroup::id
    int curveId = -1;            // -1 если не назначена
    bool ambiguous = false;
    double bestDistance = 0.0;
    double secondBestDistance = 0.0;
    int minX = 0, minY = 0, maxX = -1, maxY = -1;
    std::vector<int> componentIds;
    std::vector<PixelPoint> pixels; // все пиксели всех компонентов надписи
    BinaryPatch patch;
};

struct RecognitionCurve {
    int id = -1;                 // Curve::id
    int sourceComponentId = -1;
    std::vector<CurvePoint> centerline;
    std::vector<PixelPoint> pixels; // исходные пиксели компонента линии
    // ID надписей, упорядоченные слева направо (по minX, затем minY).
    std::vector<int> textIds;
};

class RecognitionData {
public:
    static RecognitionData build(
        const ComponentAnalysis& analysis,
        const TextGroupingResult& grouping,
        const std::vector<Curve>& curves,
        const LabelAssignmentResult& assignments,
        const std::vector<std::uint8_t>& foreground);

    int imageWidth() const { return width_; }
    int imageHeight() const { return height_; }

    const RecognitionComponent* component(int id) const;
    const RecognitionText* text(int id) const;
    const RecognitionCurve* curve(int id) const;

    // Упорядоченные слева направо надписи, однозначно связанные с кривой.
    // Неоднозначные надписи сюда не входят: у них curveId == -1.
    std::vector<const RecognitionText*> textsForCurve(int curveId) const;

    // Возвращает маску надписи или отдельного компонента; nullptr при неверном ID.
    const BinaryPatch* textPatch(int textId) const;
    BinaryPatch componentPatch(int componentId) const;

    const std::vector<RecognitionComponent>& components() const { return components_; }
    const std::vector<RecognitionText>& texts() const { return texts_; }
    const std::vector<RecognitionCurve>& curves() const { return curves_; }

private:
    int width_ = 0, height_ = 0;
    std::vector<RecognitionComponent> components_;
    std::vector<RecognitionText> texts_;
    std::vector<RecognitionCurve> curves_;
};
