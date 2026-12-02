#pragma once

#include <cstdint>
#include <string>
#include <vector>

class BmpImage
{
public:
    bool load(const std::string& filename);

    int width() const;
    int height() const;

    const std::vector<uint8_t>& pixels() const;

    // Доступ к конкретному пикселю.
    // Формат: RGBA
    uint8_t* pixel(int x, int y);
    const uint8_t* pixel(int x, int y) const;

private:
    int m_width = 0;
    int m_height = 0;

    // RGBA, 4 байта на пиксель
    std::vector<uint8_t> m_pixels;
};