#include "BmpImage.h"

#include <fstream>
#include <limits>
#include <vector>
#include <cstdint>


#pragma pack(push, 1)


// ------------------------------------------------------------
// BMP File Header
// ------------------------------------------------------------

struct BmpFileHeader
{
    uint16_t signature;
    uint32_t fileSize;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t pixelDataOffset;
};


// ------------------------------------------------------------
// BITMAPINFOHEADER
// ------------------------------------------------------------

struct BmpInfoHeader
{
    uint32_t headerSize;

    int32_t width;
    int32_t height;

    uint16_t planes;
    uint16_t bitsPerPixel;

    uint32_t compression;
    uint32_t imageSize;

    int32_t xPixelsPerMeter;
    int32_t yPixelsPerMeter;

    uint32_t colorsUsed;
    uint32_t colorsImportant;
};


// ------------------------------------------------------------
// Элемент BMP-палитры
//
// BMP хранит:
// B G R 0
// ------------------------------------------------------------

struct BmpPaletteEntry
{
    uint8_t blue;
    uint8_t green;
    uint8_t red;
    uint8_t reserved;
};


#pragma pack(pop)



bool BmpImage::load(const std::string& filename)
{
    // --------------------------------------------------------
    // Сбрасываем предыдущее изображение
    // --------------------------------------------------------

    m_width = 0;
    m_height = 0;
    m_pixels.clear();


    // --------------------------------------------------------
    // Открываем файл
    // --------------------------------------------------------

    std::ifstream file(
        filename,
        std::ios::binary
    );


    if (!file)
    {
        return false;
    }


    // --------------------------------------------------------
    // BMP File Header
    // --------------------------------------------------------

    BmpFileHeader fileHeader{};


    file.read(
        reinterpret_cast<char*>(&fileHeader),
        sizeof(fileHeader)
    );


    if (!file)
    {
        return false;
    }


    // Сигнатура BMP должна быть "BM"
    if (fileHeader.signature != 0x4D42)
    {
        return false;
    }


    // --------------------------------------------------------
    // BITMAPINFOHEADER
    // --------------------------------------------------------

    BmpInfoHeader infoHeader{};


    file.read(
        reinterpret_cast<char*>(&infoHeader),
        sizeof(infoHeader)
    );


    if (!file)
    {
        return false;
    }


    // Поддерживаем BITMAPINFOHEADER
    // и совместимые заголовки размером >= 40 байт.
    if (infoHeader.headerSize < 40)
    {
        return false;
    }


    // --------------------------------------------------------
    // Compression
    // --------------------------------------------------------
    //
    // Пока поддерживаем только BI_RGB = 0.
    //

    if (infoHeader.compression != 0)
    {
        return false;
    }


    // --------------------------------------------------------
    // Поддерживаемые глубины цвета
    // --------------------------------------------------------
    //
    // 1  bit  = 2 цвета
    // 4  bit  = 16 цветов
    // 8  bit  = 256 цветов
    // 24 bit  = True Color
    // 32 bit  = True Color
    //

    if (infoHeader.bitsPerPixel != 1 &&
        infoHeader.bitsPerPixel != 4 &&
        infoHeader.bitsPerPixel != 8 &&
        infoHeader.bitsPerPixel != 24 &&
        infoHeader.bitsPerPixel != 32)
    {
        return false;
    }


    // В BMP planes должно быть 1.
    if (infoHeader.planes != 1)
    {
        return false;
    }


    // --------------------------------------------------------
    // Проверяем размеры
    // --------------------------------------------------------

    if (infoHeader.width <= 0 ||
        infoHeader.height == 0)
    {
        return false;
    }


    // INT_MIN нельзя просто преобразовать в положительное
    // значение через -height.
    if (infoHeader.height ==
        std::numeric_limits<int32_t>::min())
    {
        return false;
    }


    m_width = infoHeader.width;


    // Отрицательная высота означает top-down BMP.
    bool topDown =
        infoHeader.height < 0;


    m_height =
        topDown
        ? -infoHeader.height
        : infoHeader.height;


    // --------------------------------------------------------
    // Размеры в size_t
    // --------------------------------------------------------

    size_t width =
        static_cast<size_t>(m_width);

    size_t height =
        static_cast<size_t>(m_height);


    // --------------------------------------------------------
    // Размер одной строки BMP
    // --------------------------------------------------------
    //
    // Каждая строка BMP выравнивается по 4 байта.
    //
    // Формула:
    //
    // ((width * bitsPerPixel + 31) / 32) * 4
    //

    size_t bitsPerPixel =
        static_cast<size_t>(
            infoHeader.bitsPerPixel
            );


    // Защита width * bitsPerPixel
    if (width >
        std::numeric_limits<size_t>::max() /
        bitsPerPixel)
    {
        m_width = 0;
        m_height = 0;
        return false;
    }


    size_t bitsPerRow =
        width * bitsPerPixel;


    // Защита bitsPerRow + 31
    if (bitsPerRow >
        std::numeric_limits<size_t>::max() - 31)
    {
        m_width = 0;
        m_height = 0;
        return false;
    }


    size_t rowSize =
        ((bitsPerRow + 31) / 32) * 4;


    // --------------------------------------------------------
    // Размер выходного RGBA-буфера
    // --------------------------------------------------------

    constexpr size_t bytesPerPixelOutput = 4;


    if (width >
        std::numeric_limits<size_t>::max() /
        bytesPerPixelOutput)
    {
        m_width = 0;
        m_height = 0;
        return false;
    }


    size_t pixelsPerRow =
        width;


    size_t bytesPerRowOutput =
        pixelsPerRow *
        bytesPerPixelOutput;


    if (height >
        std::numeric_limits<size_t>::max() /
        bytesPerRowOutput)
    {
        m_width = 0;
        m_height = 0;
        return false;
    }


    size_t totalSize =
        height *
        bytesPerRowOutput;


    // --------------------------------------------------------
    // Палитра
    // --------------------------------------------------------
    //
    // Используется только для:
    //
    // 1 bit
    // 4 bit
    // 8 bit
    //

    std::vector<BmpPaletteEntry> palette;


    if (infoHeader.bitsPerPixel <= 8)
    {
        // Максимальное количество цветов:
        //
        // 1 bit -> 2
        // 4 bit -> 16
        // 8 bit -> 256

        uint32_t defaultColors =
            1u <<
            infoHeader.bitsPerPixel;


        uint32_t colorsCount =
            infoHeader.colorsUsed != 0
            ? infoHeader.colorsUsed
            : defaultColors;


        // Некорректное количество цветов.
        if (colorsCount == 0 ||
            colorsCount > defaultColors)
        {
            m_width = 0;
            m_height = 0;
            return false;
        }


        // Проверяем размер палитры.
        size_t paletteSize =
            static_cast<size_t>(colorsCount) *
            sizeof(BmpPaletteEntry);


        // Позиция палитры:
        //
        // FileHeader + DIB Header
        //
        // Для стандартного BMP:
        // 14 + 40 = 54
        //

        std::streamoff paletteOffset =
            static_cast<std::streamoff>(
                sizeof(BmpFileHeader)
                ) +
            static_cast<std::streamoff>(
                infoHeader.headerSize
                );


        // Палитра должна находиться до pixelDataOffset.
        std::streamoff pixelOffset =
            static_cast<std::streamoff>(
                fileHeader.pixelDataOffset
                );


        // Защита от некорректного BMP.
        if (paletteOffset < 0 ||
            pixelOffset < 0 ||
            paletteOffset > pixelOffset)
        {
            m_width = 0;
            m_height = 0;
            return false;
        }


        std::streamoff paletteEnd =
            paletteOffset +
            static_cast<std::streamoff>(
                paletteSize
                );


        if (paletteEnd > pixelOffset)
        {
            m_width = 0;
            m_height = 0;
            return false;
        }


        // Переходим к палитре.
        file.seekg(
            paletteOffset,
            std::ios::beg
        );


        if (!file)
        {
            m_width = 0;
            m_height = 0;
            return false;
        }


        palette.resize(
            colorsCount
        );


        file.read(
            reinterpret_cast<char*>(
                palette.data()
                ),
            static_cast<std::streamsize>(
                paletteSize
                )
        );


        if (!file)
        {
            palette.clear();
            m_width = 0;
            m_height = 0;
            return false;
        }
    }


    // --------------------------------------------------------
    // Выделяем RGBA-буфер
    // --------------------------------------------------------

    m_pixels.resize(
        totalSize
    );


    // --------------------------------------------------------
    // Переходим к пиксельным данным
    // --------------------------------------------------------

    file.seekg(
        static_cast<std::streamoff>(
            fileHeader.pixelDataOffset
            ),
        std::ios::beg
    );


    if (!file)
    {
        m_pixels.clear();
        m_width = 0;
        m_height = 0;
        return false;
    }


    // Буфер одной строки BMP.
    std::vector<uint8_t> row(
        rowSize
    );


    // --------------------------------------------------------
    // Читаем строки
    // --------------------------------------------------------

    for (int y = 0; y < m_height; ++y)
    {
        file.read(
            reinterpret_cast<char*>(
                row.data()
                ),
            static_cast<std::streamsize>(
                rowSize
                )
        );


        if (!file)
        {
            m_pixels.clear();
            m_width = 0;
            m_height = 0;
            return false;
        }


        // ----------------------------------------------------
        // Определяем строку назначения
        // ----------------------------------------------------

        int dstY;


        if (topDown)
        {
            // BMP уже хранится сверху вниз.
            dstY = y;
        }
        else
        {
            // Обычный BMP хранится снизу вверх.
            dstY =
                m_height - 1 - y;
        }


        // ----------------------------------------------------
        // Обрабатываем пиксели
        // ----------------------------------------------------

        for (int x = 0; x < m_width; ++x)
        {
            uint8_t red = 0;
            uint8_t green = 0;
            uint8_t blue = 0;


            // =================================================
            // 1 BIT
            // =================================================
            //
            // Один байт содержит 8 пикселей.
            //
            // Первый пиксель находится в старшем бите.
            //
            // Например:
            //
            // 10110010
            // ^
            // первый пиксель
            //

            if (infoHeader.bitsPerPixel == 1)
            {
                size_t byteIndex =
                    static_cast<size_t>(x) / 8;


                int bitIndex =
                    7 - (x % 8);


                uint8_t paletteIndex =
                    static_cast<uint8_t>(
                        (row[byteIndex] >>
                            bitIndex) & 0x01
                        );


                if (paletteIndex >=
                    palette.size())
                {
                    m_pixels.clear();
                    m_width = 0;
                    m_height = 0;
                    return false;
                }


                const BmpPaletteEntry& color =
                    palette[paletteIndex];


                red =
                    color.red;

                green =
                    color.green;

                blue =
                    color.blue;
            }


            // =================================================
            // 4 BIT
            // =================================================
            //
            // Один байт содержит два пикселя.
            //
            // Первый пиксель = старшая тетрада.
            // Второй пиксель = младшая тетрада.
            //
            // XXXX YYYY
            //

            else if (infoHeader.bitsPerPixel == 4)
            {
                size_t byteIndex =
                    static_cast<size_t>(x) / 2;


                uint8_t value =
                    row[byteIndex];


                uint8_t paletteIndex;


                if ((x % 2) == 0)
                {
                    // Старшая тетрада
                    paletteIndex =
                        (value >> 4) & 0x0F;
                }
                else
                {
                    // Младшая тетрада
                    paletteIndex =
                        value & 0x0F;
                }


                if (paletteIndex >=
                    palette.size())
                {
                    m_pixels.clear();
                    m_width = 0;
                    m_height = 0;
                    return false;
                }


                const BmpPaletteEntry& color =
                    palette[paletteIndex];


                red =
                    color.red;

                green =
                    color.green;

                blue =
                    color.blue;
            }


            // =================================================
            // 8 BIT
            // =================================================
            //
            // Один пиксель = один индекс палитры.
            //

            else if (infoHeader.bitsPerPixel == 8)
            {
                size_t byteIndex =
                    static_cast<size_t>(x);


                uint8_t paletteIndex =
                    row[byteIndex];


                if (paletteIndex >=
                    palette.size())
                {
                    m_pixels.clear();
                    m_width = 0;
                    m_height = 0;
                    return false;
                }


                const BmpPaletteEntry& color =
                    palette[paletteIndex];


                red =
                    color.red;

                green =
                    color.green;

                blue =
                    color.blue;
            }


            // =================================================
            // 24 BIT
            // =================================================
            //
            // B G R
            //

            else if (infoHeader.bitsPerPixel == 24)
            {
                size_t srcIndex =
                    static_cast<size_t>(x) * 3;


                blue =
                    row[srcIndex + 0];

                green =
                    row[srcIndex + 1];

                red =
                    row[srcIndex + 2];
            }


            // =================================================
            // 32 BIT
            // =================================================
            //
            // B G R A
            //
            // Пока альфа-канал игнорируем.
            //

            else if (infoHeader.bitsPerPixel == 32)
            {
                size_t srcIndex =
                    static_cast<size_t>(x) * 4;


                blue =
                    row[srcIndex + 0];

                green =
                    row[srcIndex + 1];

                red =
                    row[srcIndex + 2];
            }


            // ------------------------------------------------
            // Записываем результат в RGBA
            // ------------------------------------------------

            size_t dstIndex =
                (
                    static_cast<size_t>(dstY) *
                    width +
                    static_cast<size_t>(x)
                    ) * 4;


            m_pixels[dstIndex + 0] =
                red;

            m_pixels[dstIndex + 1] =
                green;

            m_pixels[dstIndex + 2] =
                blue;

            // Для GTK делаем изображение полностью
            // непрозрачным.
            m_pixels[dstIndex + 3] =
                255;
        }
    }


    return true;
}


// ------------------------------------------------------------
// Width
// ------------------------------------------------------------

int BmpImage::width() const
{
    return m_width;
}


// ------------------------------------------------------------
// Height
// ------------------------------------------------------------

int BmpImage::height() const
{
    return m_height;
}


// ------------------------------------------------------------
// RGBA pixels
// ------------------------------------------------------------

const std::vector<uint8_t>& BmpImage::pixels() const
{
    return m_pixels;
}


// ------------------------------------------------------------
// Pixel
// ------------------------------------------------------------
//
// Возвращает:
// p[0] = R
// p[1] = G
// p[2] = B
// p[3] = A
//

uint8_t* BmpImage::pixel(
    int x,
    int y
)
{
    if (x < 0 ||
        x >= m_width ||
        y < 0 ||
        y >= m_height)
    {
        return nullptr;
    }


    size_t index =
        (
            static_cast<size_t>(y) *
            static_cast<size_t>(m_width) +
            static_cast<size_t>(x)
            ) * 4;


    return &m_pixels[index];
}

const uint8_t* BmpImage::pixel(
    int x,
    int y
) const
{
    if (x < 0 ||
        x >= m_width ||
        y < 0 ||
        y >= m_height)
    {
        return nullptr;
    }

    size_t index =
        (
            static_cast<size_t>(y) *
            static_cast<size_t>(m_width) +
            static_cast<size_t>(x)
            ) * 4;

    return &m_pixels[index];
}
