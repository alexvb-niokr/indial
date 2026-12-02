#pragma once

#include "BmpImage.h"

#include <cstdint>
#include <string>
#include <vector>

class BinaryImage
{
public:

    enum class ComponentType
    {
        Unknown,
        LargeObject,
        HorizontalLine,
        VerticalLine,
        SmallObject,
        DecimalPoint
    };

    struct Component
    {
        int minX;
        int maxX;
        int minY;
        int maxY;

        int width;
        int height;

        int pixelCount;
    };

    BinaryImage() = default;

    // Создать бинарную матрицу из BMP.
    // tolerance — допустимое отличие цвета от цвета фона.
    bool createFromBmp(const BmpImage& image, int tolerance = 30);

    // Сохранить матрицу в текстовый файл.
    bool saveToTextFile(const std::string& filename) const;

    bool loadFromTextFile(
        const std::string& filename
    );

    // Инверсия бинарного изображения: // 0 -> 1 // 1 -> 0 
    void invert();

    std::vector<Component> findComponents() const;

    ComponentType classifyComponent(
        const Component& component,
        const std::vector<Component>& allComponents
    ) const;

    BinaryImage removeNoise() const;

    void zhangSuenThinning();

    // Получить значение пикселя матрицы.
    uint8_t get(int x, int y) const;

    // Изменить значение пикселя матрицы.
    void set(int x, int y, uint8_t value);

    int width() const;
    int height() const;

    const std::vector<std::vector<uint8_t>>& matrix() const;

private:
    struct RGB
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };

    RGB detectBackground(const BmpImage& image) const;

    bool isBackground(
        const uint8_t* pixel,
        const RGB& background,
        int tolerance
    ) const;

    void createEmpty(int width, int height);

private:
    int m_width = 0;
    int m_height = 0;

    // matrix[y][x]
    std::vector<std::vector<uint8_t>> m_matrix;
};