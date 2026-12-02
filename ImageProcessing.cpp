#include "ImageProcessing.h"
#include "ImageDisplay.h"
void binarize_image(AppData* app)
{
    if (!app->currentImage)
    {
        set_status(
            app,
            "Ошибка: сначала откройте BMP"
        );

        return;
    }

    set_status(
        app,
        "Бинаризация изображения..."
    );


    if (!app->binaryImage.createFromBmp(
        *app->currentImage))
    {
        set_status(
            app,
            "Ошибка: не удалось выполнить бинаризацию"
        );

        return;
    }

    // Показываем бинаризированное изображение
    // вместо исходного BMP.
    show_binary_image(app);

    app->currentStage = "binarized";
    auto components =
        app->binaryImage.findComponents();

    set_status(
        app,
        "Готово: бинаризация выполнена, компонент: " +
        std::to_string(components.size())
    );
}

void invert_image(AppData* app)
{
    if (app->binaryImage.width() <= 0 ||
        app->binaryImage.height() <= 0)
    {
        set_status(
            app,
            "Ошибка: нет бинарного изображения"
        );

        return;
    }

    set_status(
        app,
        "Инверсия изображения..."
    );

    // Выполняем инверсию.
    app->binaryImage.invert();

    show_binary_image(app);

    app->currentStage = "inverted";

    set_status(
        app,
        "Готово: изображение инвертировано"
    );
}

void thin_image(AppData* app)
{
    if (app->binaryImage.width() <= 0 ||
        app->binaryImage.height() <= 0)
    {
        set_status(
            app,
            "Ошибка: нет бинарного изображения"
        );

        return;
    }

    set_status(
        app,
        "Утоньшение линий Zhang–Suen..."
    );

    app->binaryImage.zhangSuenThinning();

    show_binary_image(app);
    app->currentStage = "thinned";

    set_status(
        app,
        "Готово: линии утоньшены"
    );
}

void remove_noise(AppData* app)
{
    if (app->binaryImage.width() <= 0 ||
        app->binaryImage.height() <= 0)
    {
        set_status(
            app,
            "Ошибка: нет бинарного изображения"
        );

        return;
    }

    set_status(
        app,
        "Удаление шума..."
    );

    auto componentsBefore =
        app->binaryImage.findComponents();

    app->binaryImage =
        app->binaryImage.removeNoise();

    auto componentsAfter =
        app->binaryImage.findComponents();

    int removed =
        static_cast<int>(
            componentsBefore.size()
            ) -
        static_cast<int>(
            componentsAfter.size()
            );

    show_binary_image(app);
    app->currentStage = "filtered";

    set_status(
        app,
        "Готово: удалено компонент: " +
        std::to_string(removed)
    );
}
