#include "RecognitionData.h"

#include <algorithm>
#include <stdexcept>

namespace {
BinaryPatch makePatch(int minX, int minY, int maxX, int maxY,
                      const std::vector<PixelPoint>& points) {
    BinaryPatch patch;
    if (maxX < minX || maxY < minY) return patch;
    patch.originX = minX; patch.originY = minY;
    patch.width = maxX - minX + 1;
    patch.height = maxY - minY + 1;
    patch.pixels.assign(static_cast<std::size_t>(patch.width) * patch.height, 0);
    for (const auto& p : points)
        if (p.x >= minX && p.x <= maxX && p.y >= minY && p.y <= maxY)
            patch.pixels[static_cast<std::size_t>(p.y - minY) * patch.width + (p.x - minX)] = 1;
    return patch;
}
}

RecognitionData RecognitionData::build(
    const ComponentAnalysis& analysis,
    const TextGroupingResult& grouping,
    const std::vector<Curve>& curves,
    const LabelAssignmentResult& assignments,
    const std::vector<std::uint8_t>& foreground) {

    const std::size_t imageSize = static_cast<std::size_t>(analysis.width) * analysis.height;
    if (analysis.width <= 0 || analysis.height <= 0 ||
        analysis.labels.size() != imageSize || foreground.size() != imageSize)
        throw std::invalid_argument("Некорректные размеры данных сегментации");

    RecognitionData data;
    data.width_ = analysis.width; data.height_ = analysis.height;
    data.components_.resize(analysis.components.size());

    std::vector<int> componentToText(analysis.components.size(), -1);
    for (const auto& group : grouping.groups)
        for (int cid : group.componentIds)
            if (cid >= 0 && static_cast<std::size_t>(cid) < componentToText.size())
                componentToText[cid] = group.id;

    for (const auto& info : analysis.components) {
        auto& dst = data.components_[static_cast<std::size_t>(info.id)];
        dst.id = info.id; dst.bounds = info;
        dst.textGroupId = componentToText[static_cast<std::size_t>(info.id)];
    }

    // Один проход по изображению: пиксели принадлежат ровно одному компоненту.
    for (int y = 0; y < analysis.height; ++y) {
        for (int x = 0; x < analysis.width; ++x) {
            const std::size_t pos = static_cast<std::size_t>(y) * analysis.width + x;
            const int cid = analysis.labels[pos];
            if (foreground[pos] && cid >= 0 && static_cast<std::size_t>(cid) < data.components_.size())
                data.components_[static_cast<std::size_t>(cid)].pixels.push_back({x, y});
        }
    }

    data.texts_.reserve(grouping.groups.size());
    for (const auto& group : grouping.groups) {
        RecognitionText text;
        text.id = group.id;
        text.minX = group.minX; text.minY = group.minY;
        text.maxX = group.maxX; text.maxY = group.maxY;
        text.componentIds = group.componentIds;
        for (int cid : group.componentIds) {
            const auto* comp = data.component(cid);
            if (comp) text.pixels.insert(text.pixels.end(), comp->pixels.begin(), comp->pixels.end());
        }
        text.patch = makePatch(text.minX, text.minY, text.maxX, text.maxY, text.pixels);
        data.texts_.push_back(std::move(text));
    }

    for (const auto& a : assignments.assignments) {
        auto it = std::find_if(data.texts_.begin(), data.texts_.end(),
            [&](const RecognitionText& t) { return t.id == a.textGroupId; });
        if (it != data.texts_.end()) {
            it->curveId = a.curveId;
            it->ambiguous = a.ambiguous;
            it->bestDistance = a.distance;
            it->secondBestDistance = a.secondBestDistance;
        }
    }

    for (const auto& src : curves) {
        RecognitionCurve curve;
        curve.id = src.id;
        curve.sourceComponentId = src.sourceComponentId;
        curve.centerline = src.points;
        const auto* source = data.component(src.sourceComponentId);
        if (source) curve.pixels = source->pixels;

        // Формируем список по фактическим результатам назначения и сортируем
        // надписи слева направо. Не полагаемся на порядок исходных ID.
        for (const auto& text : data.texts_)
            if (text.curveId == src.id && !text.ambiguous)
                curve.textIds.push_back(text.id);

        std::sort(curve.textIds.begin(), curve.textIds.end(),
            [&data](int leftId, int rightId) {
                const auto* left = data.text(leftId);
                const auto* right = data.text(rightId);
                if (!left || !right) return leftId < rightId;
                if (left->minX != right->minX) return left->minX < right->minX;
                if (left->minY != right->minY) return left->minY < right->minY;
                return leftId < rightId;
            });

        data.curves_.push_back(std::move(curve));
    }
    return data;
}

const RecognitionComponent* RecognitionData::component(int id) const {
    if (id < 0 || static_cast<std::size_t>(id) >= components_.size()) return nullptr;
    return &components_[static_cast<std::size_t>(id)];
}
const RecognitionText* RecognitionData::text(int id) const {
    auto it = std::find_if(texts_.begin(), texts_.end(), [id](const auto& v) { return v.id == id; });
    return it == texts_.end() ? nullptr : &*it;
}
const RecognitionCurve* RecognitionData::curve(int id) const {
    auto it = std::find_if(curves_.begin(), curves_.end(), [id](const auto& v) { return v.id == id; });
    return it == curves_.end() ? nullptr : &*it;
}
const BinaryPatch* RecognitionData::textPatch(int id) const {
    const auto* item = text(id); return item ? &item->patch : nullptr;
}
BinaryPatch RecognitionData::componentPatch(int id) const {
    const auto* item = component(id);
    if (!item) return {};
    return makePatch(item->bounds.minX, item->bounds.minY,
                     item->bounds.maxX, item->bounds.maxY, item->pixels);
}

std::vector<const RecognitionText*> RecognitionData::textsForCurve(int curveId) const {
    std::vector<const RecognitionText*> result;
    const auto* item = curve(curveId);
    if (!item) return result;
    result.reserve(item->textIds.size());
    for (int textId : item->textIds) {
        const auto* label = text(textId);
        if (label) result.push_back(label);
    }
    return result;
}
