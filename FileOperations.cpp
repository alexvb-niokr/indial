#include "FileOperations.h"
#include "ImageDisplay.h"
#include <filesystem>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
static void open_file_finished(
    GObject* source_object,
    GAsyncResult* result,
    gpointer user_data
)
{
    AppData* app =
        static_cast<AppData*>(user_data);

    GtkFileDialog* dialog =
        GTK_FILE_DIALOG(source_object);

    GError* error = nullptr;


    GFile* file =
        gtk_file_dialog_open_finish(
            dialog,
            result,
            &error
        );


    // Пользователь нажал Cancel
    if (!file)
    {
        if (error)
        {
            g_error_free(error);
        }

        g_object_unref(dialog);

        return;
    }


    char* path =
        g_file_get_path(file);


    // Загружаем BMP нашим reader'ом.
    BmpImage bmp;


    if (!bmp.load(path))
    {
        GtkAlertDialog* alert =
            gtk_alert_dialog_new(
                "Не удалось загрузить BMP."
            );

        gtk_alert_dialog_show(
            alert,
            GTK_WINDOW(app->window)
        );

        g_object_unref(alert);

        g_free(path);
        g_object_unref(file);
        g_object_unref(dialog);

        return;
    }


    g_print(
        "BMP загружен: %d x %d\n",
        bmp.width(),
        bmp.height()
    );


    // Показываем изображение.
    app->currentImage =
        std::make_unique<BmpImage>(std::move(bmp));

    app->currentFilePath = path;

    show_bmp(app, *app->currentImage);


    g_free(path);
    g_object_unref(file);
    g_object_unref(dialog);
}

void open_bmp(AppData* app)
{
    set_status(
        app,
        "Открытие BMP..."
    );

    GtkFileDialog* dialog =
        gtk_file_dialog_new();


    // Фильтр BMP
    GtkFileFilter* filter =
        gtk_file_filter_new();


    gtk_file_filter_set_name(
        filter,
        "BMP images"
    );


    gtk_file_filter_add_pattern(
        filter,
        "*.bmp"
    );

    gtk_file_filter_add_pattern(
        filter,
        "*.BMP"
    );


    GListStore* filters =
        g_list_store_new(
            GTK_TYPE_FILE_FILTER
        );


    g_list_store_append(
        filters,
        filter
    );


    gtk_file_dialog_set_filters(
        dialog,
        G_LIST_MODEL(filters)
    );


    g_object_unref(filter);
    g_object_unref(filters);


    gtk_file_dialog_open(
        dialog,
        GTK_WINDOW(app->window),
        nullptr,
        open_file_finished,
        app
    );
}

void save_matrix(AppData* app)
{
    if (app->binaryImage.width() <= 0 ||
        app->binaryImage.height() <= 0)
    {
        set_status(
            app,
            "Ошибка: нет матрицы для сохранения"
        );
        return;
    }

    namespace fs = std::filesystem;

    try
    {
        fs::path directory =
            fs::current_path() / "results";

        fs::create_directories(directory);

        auto now = std::chrono::system_clock::now();

        auto timeT =
            std::chrono::system_clock::to_time_t(now);

        std::tm localTime{};
        localtime_s(&localTime, &timeT);

        std::ostringstream timestamp;

        timestamp << std::put_time(
            &localTime,
            "%Y-%m-%d_%H-%M-%S"
        );

        std::string filename =
            timestamp.str() + "_" +
            app->currentStage + ".txt";

        fs::path filePath =
            directory / filename;

        if (!app->binaryImage.saveToTextFile(
            filePath.string()))
        {
            set_status(
                app,
                "Ошибка: не удалось сохранить матрицу"
            );
            return;
        }

        set_status(
            app,
            "Матрица сохранена: " +
            filePath.string()
        );
    }
    catch (const fs::filesystem_error&)
    {
        set_status(
            app,
            "Ошибка при создании каталога сохранения"
        );
    }
}

static void on_matrix_file_selected(
    GObject* sourceObject,
    GAsyncResult* result,
    gpointer userData
)
{
    auto* app = static_cast<AppData*>(userData);

    GError* error = nullptr;

    GFile* file =
        gtk_file_dialog_open_finish(
            GTK_FILE_DIALOG(sourceObject),
            result,
            &error
        );

    if (file == nullptr)
    {
        if (error != nullptr)
        {
            g_error_free(error);
        }

        return;
    }

    char* filepath =
        g_file_get_path(file);

    if (filepath == nullptr)
    {
        g_object_unref(file);
        set_status(app, "Ошибка: не удалось получить путь к файлу");
        return;
    }

    if (!app->binaryImage.loadFromTextFile(filepath))
    {
        set_status(
            app,
            "Ошибка: файл не является корректной бинарной матрицей"
        );

        g_free(filepath);
        g_object_unref(file);
        return;
    }

    // Запоминаем загруженный файл и этап обработки.
    app->currentFilePath = filepath;

    std::string filename =
        std::filesystem::path(filepath).filename().string();

    std::string stage = "loaded";

    const std::vector<std::pair<std::string, std::string>> stages = {
        { "_binarized.txt", "binarized" },
        { "_filtered.txt", "filtered" },
        { "_inverted.txt", "inverted" },
        { "_thinned.txt", "thinned" }
    };

    for (const auto& item : stages)
    {
        if (filename.size() >= item.first.size() &&
            filename.compare(
                filename.size() - item.first.size(),
                item.first.size(),
                item.first
            ) == 0)
        {
            stage = item.second;
            break;
        }
    }

    app->currentStage = stage;

    show_binary_image(app);

    set_status(
        app,
        "Загружена матрица: " +
        filename +
        " (" +
        std::to_string(app->binaryImage.width()) +
        " × " +
        std::to_string(app->binaryImage.height()) +
        ")"
    );

    g_free(filepath);
    g_object_unref(file);
}

void open_matrix_file(AppData* app)
{
    GtkFileDialog* dialog =
        gtk_file_dialog_new();

    gtk_file_dialog_set_title(
        dialog,
        "Открыть бинарную матрицу"
    );

    GtkFileFilter* filter =
        gtk_file_filter_new();

    gtk_file_filter_set_name(
        filter,
        "Текстовые файлы матриц (*.txt)"
    );

    gtk_file_filter_add_pattern(
        filter,
        "*.txt"
    );

    GListStore* filters =
        g_list_store_new(GTK_TYPE_FILE_FILTER);

    g_list_store_append(filters, filter);

    gtk_file_dialog_set_filters(
        dialog,
        G_LIST_MODEL(filters)
    );

    gtk_file_dialog_open(
        dialog,
        GTK_WINDOW(app->window),
        nullptr,
        on_matrix_file_selected,
        app
    );

    g_object_unref(filters);
    g_object_unref(filter);
    g_object_unref(dialog);
}
