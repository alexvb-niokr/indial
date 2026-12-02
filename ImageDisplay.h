#pragma once
#include <string>
#include "AppData.h"
void set_status(AppData* app, const std::string& message);
void show_bmp(AppData* app, const BmpImage& bmp);
void show_binary_image(AppData* app);
void show_filtered_image(AppData* app);

#include <cstdint>
#include <vector>
void show_rgba_image(AppData* app, int width, int height, const std::vector<std::uint8_t>& pixels);
