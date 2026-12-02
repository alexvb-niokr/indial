#include "BinaryImage.h"

#include <queue>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <fstream>
#include <string>
#include <utility>

BinaryImage::RGB BinaryImage::detectBackground(const BmpImage& image) const
{
    /*
        Берём пиксели с границы изображения.

        Обычно фон занимает большую часть границы,
        поэтому наиболее часто встречающийся цвет
        принимаем за цвет фона.
    */

    std::map<uint32_t, int> colorCount;

    const int width = image.width();
    const int height = image.height();

    auto addPixel = [&](int x, int y)
        {
            const uint8_t* p = image.pixel(x, y);

            uint32_t key =
                (static_cast<uint32_t>(p[0]) << 16) |
                (static_cast<uint32_t>(p[1]) << 8) |
                static_cast<uint32_t>(p[2]);

            colorCount[key]++;
        };

    // Верхняя и нижняя границы
    for (int x = 0; x < width; ++x)
    {
        addPixel(x, 0);

        if (height > 1)
            addPixel(x, height - 1);
    }

    // Левая и правая границы
    for (int y = 1; y < height - 1; ++y)
    {
        addPixel(0, y);

        if (width > 1)
            addPixel(width - 1, y);
    }

    uint32_t bestColor = 0;
    int bestCount = 0;

    for (const auto& [color, count] : colorCount)
    {
        if (count > bestCount)
        {
            bestColor = color;
            bestCount = count;
        }
    }

    RGB background;

    background.r = static_cast<uint8_t>((bestColor >> 16) & 0xFF);
    background.g = static_cast<uint8_t>((bestColor >> 8) & 0xFF);
    background.b = static_cast<uint8_t>(bestColor & 0xFF);

    return background;
}


bool BinaryImage::isBackground(
    const uint8_t* pixel,
    const RGB& background,
    int tolerance
) const
{
    /*
        Евклидово расстояние между цветами:

        distance =
            sqrt(
                (R-Rb)^2 +
                (G-Gb)^2 +
                (B-Bb)^2
            )

        Если расстояние небольшое — считаем пиксель фоном.
    */

    const int dr =
        static_cast<int>(pixel[0]) -
        static_cast<int>(background.r);

    const int dg =
        static_cast<int>(pixel[1]) -
        static_cast<int>(background.g);

    const int db =
        static_cast<int>(pixel[2]) -
        static_cast<int>(background.b);

    const int distanceSquared =
        dr * dr +
        dg * dg +
        db * db;

    return distanceSquared <= tolerance * tolerance;
}


bool BinaryImage::createFromBmp(
    const BmpImage& image,
    int tolerance
)
{
    m_width = image.width();
    m_height = image.height();

    if (m_width <= 0 || m_height <= 0)
    {
        m_matrix.clear();
        return false;
    }

    RGB background = detectBackground(image);

    /*
        Создаём матрицу:

            m_matrix[y][x]

        Размер:

            height строк
            width элементов в каждой строке
    */

    m_matrix.assign(
        m_height,
        std::vector<uint8_t>(m_width, 0)
    );

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            const uint8_t* pixel = image.pixel(x, y);

            if (isBackground(pixel, background, tolerance))
            {
                m_matrix[y][x] = 0;
            }
            else
            {
                m_matrix[y][x] = 1;
            }
        }
    }

    return true;
}


bool BinaryImage::saveToTextFile(
    const std::string& filename
) const
{
    if (m_matrix.empty())
        return false;

    std::ofstream file(filename);

    if (!file)
        return false;

    /*
        Записываем матрицу без пробелов:

        000000000
        000111000
        001111100
        000111000
        000000000

        Каждая строка файла = одна строка матрицы.
    */

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            file << static_cast<int>(m_matrix[y][x]);
        }

        file << '\n';
    }

    return file.good();
}

bool BinaryImage::loadFromTextFile(
    const std::string& filename
)
{
    std::ifstream file(filename);

    if (!file.is_open())
        return false;

    std::vector<std::vector<uint8_t>> newMatrix;

    std::string line;
    size_t expectedWidth = 0;

    while (std::getline(file, line))
    {
        // Убираем CR, если файл использует Windows CRLF.
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        // Пропускаем пустые строки.
        if (line.empty())
            continue;

        std::vector<uint8_t> row;
        row.reserve(line.size());

        for (char ch : line)
        {
            if (ch != '0' && ch != '1')
                return false;

            row.push_back(
                static_cast<uint8_t>(ch - '0')
            );
        }

        if (expectedWidth == 0)
        {
            expectedWidth = row.size();
        }
        else if (row.size() != expectedWidth)
        {
            // Все строки матрицы должны иметь одинаковую ширину.
            return false;
        }

        newMatrix.push_back(std::move(row));
    }

    if (file.bad() ||
        newMatrix.empty() ||
        expectedWidth == 0)
    {
        return false;
    }

    // Заменяем текущую матрицу только после успешного чтения.
    m_matrix = std::move(newMatrix);

    m_height = static_cast<int>(m_matrix.size());
    m_width = static_cast<int>(expectedWidth);

    return true;
}


uint8_t BinaryImage::get(int x, int y) const
{
    if (x < 0 || x >= m_width ||
        y < 0 || y >= m_height)
    {
        return 0;
    }

    return m_matrix[y][x];
}


void BinaryImage::set(int x, int y, uint8_t value)
{
    if (x < 0 || x >= m_width ||
        y < 0 || y >= m_height)
    {
        return;
    }

    m_matrix[y][x] = value ? 1 : 0;
}


int BinaryImage::width() const
{
    return m_width;
}


int BinaryImage::height() const
{
    return m_height;
}


const std::vector<std::vector<uint8_t>>& BinaryImage::matrix() const
{
    return m_matrix;
}

void BinaryImage::invert()
{
    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            m_matrix[y][x] =
                m_matrix[y][x] == 0 ? 1 : 0;
        }
    }
}

std::vector<BinaryImage::Component>
BinaryImage::findComponents() const
{
    std::vector<Component> components;

    if (m_width <= 0 || m_height <= 0)
        return components;

    std::vector<std::vector<bool>> visited(
        m_height,
        std::vector<bool>(m_width, false)
    );

    // 8 направлений.
    const int dx[] =
    {
        -1, 0, 1,
        -1,    1,
        -1, 0, 1
    };

    const int dy[] =
    {
        -1, -1, -1,
         0,      0,
         1,  1,  1
    };

    for (int startY = 0; startY < m_height; ++startY)
    {
        for (int startX = 0; startX < m_width; ++startX)
        {
            if (visited[startY][startX])
                continue;

            if (m_matrix[startY][startX] == 0)
                continue;

            Component component;

            component.minX = startX;
            component.maxX = startX;
            component.minY = startY;
            component.maxY = startY;
            component.pixelCount = 0;

            std::queue<std::pair<int, int>> queue;

            queue.push({ startX, startY });
            visited[startY][startX] = true;

            while (!queue.empty())
            {
                auto [x, y] = queue.front();
                queue.pop();

                ++component.pixelCount;

                component.minX =
                    std::min(component.minX, x);

                component.maxX =
                    std::max(component.maxX, x);

                component.minY =
                    std::min(component.minY, y);

                component.maxY =
                    std::max(component.maxY, y);

                for (int direction = 0; direction < 8; ++direction)
                {
                    int nx = x + dx[direction];
                    int ny = y + dy[direction];

                    if (nx < 0 || nx >= m_width)
                        continue;

                    if (ny < 0 || ny >= m_height)
                        continue;

                    if (visited[ny][nx])
                        continue;

                    if (m_matrix[ny][nx] == 0)
                        continue;

                    visited[ny][nx] = true;

                    queue.push({ nx, ny });
                }
            }

            component.width =
                component.maxX - component.minX + 1;

            component.height =
                component.maxY - component.minY + 1;

            components.push_back(component);
        }
    }

    return components;
}

void BinaryImage::createEmpty(
    int width,
    int height
)
{
    m_width = width;
    m_height = height;

    m_matrix.assign(
        height,
        std::vector<uint8_t>(
            width,
            0
        )
    );
}

BinaryImage::ComponentType
BinaryImage::classifyComponent(
    const Component& component,
    const std::vector<Component>& allComponents
) const
{
    const int width = component.width;
    const int height = component.height;
    const int pixels = component.pixelCount;

    // ---------------------------------------------------------
    // 1. Очень длинная горизонтальная линия
    // ---------------------------------------------------------

    if (width >= 10 && width >= height * 10)
    {
        return ComponentType::HorizontalLine;
    }

    // ---------------------------------------------------------
    // 2. Очень длинная вертикальная линия
    // ---------------------------------------------------------

    if (height >= 10 && height >= width * 10)
    {
        return ComponentType::VerticalLine;
    }

    // ---------------------------------------------------------
    // 3. Большой объект
    //
    // Пока используем достаточно простое правило.
    // Позже можем сделать его более интеллектуальным.
    // ---------------------------------------------------------

    if (height >= 15 || width >= 15 || pixels >= 100)
    {
        return ComponentType::LargeObject;
    }

    // ---------------------------------------------------------
    // 4. Маленький объект.
    //
    // Проверяем, может ли он быть десятичной точкой.
    // ---------------------------------------------------------

    if (width <= 12 &&
        height <= 12 &&
        pixels <= 80)
    {
        const int centerX =
            (component.minX + component.maxX) / 2;

        const int centerY =
            (component.minY + component.maxY) / 2;

        for (const Component& other : allComponents)
        {
            if (&other == &component)
                continue;

            // Нас интересуют только достаточно крупные
            // компоненты, которые могут быть цифрами.
            if (other.height < 15 &&
                other.width < 15 &&
                other.pixelCount < 100)
            {
                continue;
            }

            // Точка должна находиться не слишком далеко
            // от крупного объекта по горизонтали.
            int horizontalDistance = 0;

            if (centerX < other.minX)
            {
                horizontalDistance =
                    other.minX - centerX;
            }
            else if (centerX > other.maxX)
            {
                horizontalDistance =
                    centerX - other.maxX;
            }

            if (horizontalDistance > 40)
                continue;

            // Точка обычно находится около нижней части
            // цифры.
            int verticalDistance =
                std::abs(
                    centerY - other.maxY
                );

            if (verticalDistance <= 20)
            {
                return ComponentType::DecimalPoint;
            }
        }
    }

    return ComponentType::SmallObject;
}

BinaryImage BinaryImage::removeNoise() const
{
    BinaryImage result;

    if (m_width <= 0 || m_height <= 0)
        return result;

    result.createEmpty(
        m_width,
        m_height
    );

    // Находим все связные компоненты.
    std::vector<Component> components =
        findComponents();

    for (const Component& component : components)
    {
        ComponentType type =
            classifyComponent(
                component,
                components
            );

        bool keep = false;

        switch (type)
        {
        case ComponentType::LargeObject:
            keep = true;
            break;

        case ComponentType::HorizontalLine:
            keep = true;
            break;

        case ComponentType::VerticalLine:
            keep = true;
            break;

        case ComponentType::DecimalPoint:
            keep = true;
            break;

        case ComponentType::SmallObject:
            keep = false;
            break;

        case ComponentType::Unknown:
            keep = false;
            break;
        }

        if (!keep)
            continue;

        // Копируем компонент в результат.
        for (int y = component.minY;
            y <= component.maxY;
            ++y)
        {
            for (int x = component.minX;
                x <= component.maxX;
                ++x)
            {
                if (m_matrix[y][x] == 1)
                {
                    result.m_matrix[y][x] = 1;
                }
            }
        }
    }

    return result;
}

void BinaryImage::zhangSuenThinning()
{
    if (m_width < 3 || m_height < 3)
        return;

    bool changed = true;

    while (changed)
    {
        changed = false;

        std::vector<std::pair<int, int>> toDelete;

        // =====================================================
        // ШАГ 1
        // =====================================================

        for (int y = 1; y < m_height - 1; ++y)
        {
            for (int x = 1; x < m_width - 1; ++x)
            {
                if (m_matrix[y][x] != 1)
                    continue;

                // Соседи по часовой стрелке:
                //
                // P9 P2 P3
                // P8 P1 P4
                // P7 P6 P5

                int p2 = m_matrix[y - 1][x];
                int p3 = m_matrix[y - 1][x + 1];
                int p4 = m_matrix[y][x + 1];
                int p5 = m_matrix[y + 1][x + 1];
                int p6 = m_matrix[y + 1][x];
                int p7 = m_matrix[y + 1][x - 1];
                int p8 = m_matrix[y][x - 1];
                int p9 = m_matrix[y - 1][x - 1];

                int B =
                    p2 + p3 + p4 + p5 +
                    p6 + p7 + p8 + p9;

                if (B < 2 || B > 6)
                    continue;

                int A = 0;

                if (p2 == 0 && p3 == 1) ++A;
                if (p3 == 0 && p4 == 1) ++A;
                if (p4 == 0 && p5 == 1) ++A;
                if (p5 == 0 && p6 == 1) ++A;
                if (p6 == 0 && p7 == 1) ++A;
                if (p7 == 0 && p8 == 1) ++A;
                if (p8 == 0 && p9 == 1) ++A;
                if (p9 == 0 && p2 == 1) ++A;

                if (A != 1)
                    continue;

                if (p2 * p4 * p6 != 0)
                    continue;

                if (p4 * p6 * p8 != 0)
                    continue;

                toDelete.push_back({ x, y });
            }
        }

        for (const auto& point : toDelete)
        {
            m_matrix[point.second][point.first] = 0;
        }

        if (!toDelete.empty())
            changed = true;

        toDelete.clear();

        // =====================================================
        // ШАГ 2
        // =====================================================

        for (int y = 1; y < m_height - 1; ++y)
        {
            for (int x = 1; x < m_width - 1; ++x)
            {
                if (m_matrix[y][x] != 1)
                    continue;

                int p2 = m_matrix[y - 1][x];
                int p3 = m_matrix[y - 1][x + 1];
                int p4 = m_matrix[y][x + 1];
                int p5 = m_matrix[y + 1][x + 1];
                int p6 = m_matrix[y + 1][x];
                int p7 = m_matrix[y + 1][x - 1];
                int p8 = m_matrix[y][x - 1];
                int p9 = m_matrix[y - 1][x - 1];

                int B =
                    p2 + p3 + p4 + p5 +
                    p6 + p7 + p8 + p9;

                if (B < 2 || B > 6)
                    continue;

                int A = 0;

                if (p2 == 0 && p3 == 1) ++A;
                if (p3 == 0 && p4 == 1) ++A;
                if (p4 == 0 && p5 == 1) ++A;
                if (p5 == 0 && p6 == 1) ++A;
                if (p6 == 0 && p7 == 1) ++A;
                if (p7 == 0 && p8 == 1) ++A;
                if (p8 == 0 && p9 == 1) ++A;
                if (p9 == 0 && p2 == 1) ++A;

                if (A != 1)
                    continue;

                if (p2 * p4 * p8 != 0)
                    continue;

                if (p2 * p6 * p8 != 0)
                    continue;

                toDelete.push_back({ x, y });
            }
        }

        for (const auto& point : toDelete)
        {
            m_matrix[point.second][point.first] = 0;
        }

        if (!toDelete.empty())
            changed = true;
    }
}