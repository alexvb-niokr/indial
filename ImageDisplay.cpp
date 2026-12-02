#include "ImageDisplay.h"
#include <cstdint>
#include <vector>
void set_status(
    AppData* app,
    const std::string& message
)
{
    gtk_label_set_text(
        GTK_LABEL(app->statusLabel),
        message.c_str()
    );

    // Чтобы GTK успел отобразить сообщение
    // перед началом следующей операции.
    while (g_main_context_pending(nullptr))
    {
        g_main_context_iteration(
            nullptr,
            false
        );
    }
}

void show_bmp(
    AppData* app,
    const BmpImage& bmp
)
{
    app->showingAssociationVisualization = false;
    int width = bmp.width();
    int height = bmp.height();

    const std::vector<uint8_t>& pixels =
        bmp.pixels();

    // GdkTexture использует данные после выхода
    // из этой функции, поэтому создаём отдельную копию.
    auto* data =
        new std::vector<uint8_t>(pixels);

    GBytes* bytes =
        g_bytes_new_with_free_func(
            data->data(),
            data->size(),

            [](gpointer user_data)
            {
                delete static_cast<
                    std::vector<uint8_t>*
                >(user_data);
            },

            data
        );


    GdkTexture* texture =
        gdk_memory_texture_new(
            width,
            height,

            // RGBA, alpha = 255
            GDK_MEMORY_R8G8B8A8,

            bytes,

            static_cast<gsize>(width) * 4
        );


    g_bytes_unref(bytes);


    // Передаём texture в GtkPicture.
    gtk_picture_set_paintable(
        GTK_PICTURE(app->picture),
        GDK_PAINTABLE(texture)
    );


    // Изображение сохраняет пропорции.
    gtk_picture_set_content_fit(
        GTK_PICTURE(app->picture),
        GTK_CONTENT_FIT_CONTAIN
    );


    // Разрешаем картинке занимать доступное пространство.
    gtk_widget_set_hexpand(
        app->picture,
        TRUE
    );

    gtk_widget_set_vexpand(
        app->picture,
        TRUE
    );

    set_status(
        app,
        "Готово: BMP загружен (" +
        std::to_string(width) +
        " × " +
        std::to_string(height) +
        ")"
    );


    g_object_unref(texture);
}

void show_binary_image(
    AppData* app
)
{
    app->showingAssociationVisualization = false;
  

    int width = app->binaryImage.width();
    int height = app->binaryImage.height();

    if (width <= 0 || height <= 0)
        return;

    std::vector<uint8_t> pixels(
        static_cast<size_t>(width) *
        static_cast<size_t>(height) *
        4
    );

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            uint8_t value =
                app->binaryImage.get(x, y);

            uint8_t color =
                value == 0 ? 255 : 0;

            size_t index =
                (
                    static_cast<size_t>(y) *
                    static_cast<size_t>(width) +
                    static_cast<size_t>(x)
                    ) * 4;

            pixels[index + 0] = color;
            pixels[index + 1] = color;
            pixels[index + 2] = color;
            pixels[index + 3] = 255;
        }
    }

    GBytes* bytes = g_bytes_new(
        pixels.data(),
        pixels.size()
    );

    GdkTexture* texture =
        gdk_memory_texture_new(
            width,
            height,
            GDK_MEMORY_R8G8B8A8,
            bytes,
            static_cast<size_t>(width) * 4
        );

    gtk_picture_set_paintable(
        GTK_PICTURE(app->picture),
        GDK_PAINTABLE(texture)
    );

    gtk_widget_set_visible(
        app->picture,
        TRUE
    );

    

    g_object_unref(texture);
    g_bytes_unref(bytes);
}

void show_filtered_image(
    AppData* app
)
{
    app->showingAssociationVisualization = false;
    int width =
        app->filteredImage.width();

    int height =
        app->filteredImage.height();

    if (width <= 0 || height <= 0)
        return;

    std::vector<uint8_t> pixels(
        static_cast<size_t>(width) *
        static_cast<size_t>(height) *
        4
    );

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            uint8_t value =
                app->filteredImage.get(x, y);

            uint8_t color =
                value == 0 ? 255 : 0;

            size_t index =
                (
                    static_cast<size_t>(y) *
                    static_cast<size_t>(width) +
                    static_cast<size_t>(x)
                    ) * 4;

            pixels[index + 0] = color;
            pixels[index + 1] = color;
            pixels[index + 2] = color;
            pixels[index + 3] = 255;
        }
    }

    GBytes* bytes =
        g_bytes_new(
            pixels.data(),
            pixels.size()
        );

    GdkTexture* texture =
        gdk_memory_texture_new(
            width,
            height,
            GDK_MEMORY_R8G8B8A8,
            bytes,
            static_cast<size_t>(width) * 4
        );

    gtk_picture_set_paintable(
        GTK_PICTURE(app->picture),
        GDK_PAINTABLE(texture)
    );

    gtk_widget_set_visible(
        app->picture,
        TRUE
    );

    g_object_unref(texture);
    g_bytes_unref(bytes);
}


void show_rgba_image(
    AppData* app,
    int width,
    int height,
    const std::vector<std::uint8_t>& pixels)
{
    if (!app || !app->picture || width <= 0 || height <= 0 ||
        pixels.size() != static_cast<std::size_t>(width) * height * 4)
        return;

    // GBytes владеет копией пиксельного буфера до уничтожения texture.
    GBytes* bytes = g_bytes_new(pixels.data(), pixels.size());
    GdkTexture* texture = gdk_memory_texture_new(
        width, height, GDK_MEMORY_R8G8B8A8, bytes,
        static_cast<gsize>(width) * 4);

    gtk_picture_set_paintable(
        GTK_PICTURE(app->picture), GDK_PAINTABLE(texture));
    gtk_picture_set_content_fit(
        GTK_PICTURE(app->picture), GTK_CONTENT_FIT_CONTAIN);

    g_object_unref(texture);
    g_bytes_unref(bytes);

    set_status(app, "Отображена визуализация привязки надписей к кривым");
}
