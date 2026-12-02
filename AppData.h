#pragma once
#include <gtk/gtk.h>
#include <memory>
#include <string>
#include "BmpImage.h"
#include "BinaryImage.h"
#include "RecognitionData.h"

struct AppData
{
    GtkWidget* window = nullptr;
    GtkWidget* picture = nullptr;
    GtkWidget* scrolled = nullptr;
    GtkWidget* statusLabel = nullptr;
    std::unique_ptr<BmpImage> currentImage;
    BinaryImage binaryImage;
    BinaryImage filteredImage;
    std::string currentFilePath;
    std::string currentStage = "binarized";
    bool showingAssociationVisualization = false;
    RecognitionData recognitionData;
    bool hasRecognitionData = false;
};
