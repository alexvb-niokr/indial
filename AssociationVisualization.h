#pragma once

#include "BinaryImage.h"
#include "CurveExtractor.h"
#include "TextGrouper.h"
#include "LabelAssigner.h"

#include <cstdint>
#include <vector>

std::vector<std::uint8_t> create_association_overlay(
    const BinaryImage& image,
    const std::vector<Curve>& curves,
    const std::vector<TextGroup>& groups,
    const LabelAssignmentResult& assignments);
