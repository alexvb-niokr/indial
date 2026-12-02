#include "MainMenu.h"

GtkWidget* create_main_menu(
    AppData* app
)
{
    // --------------------------------------------------------
    // Главное меню
    // --------------------------------------------------------

    GMenu* menu =
        g_menu_new();


    // ========================================================
    // Файл
    // ========================================================

    GMenu* file_menu =
        g_menu_new();


    g_menu_append(
        file_menu,
        "Открыть BMP...",
        "app.open"
    );

    g_menu_append(
        file_menu,
        "Открыть матрицу из файла...",
        "app.open_matrix"
    );


    g_menu_append(
        file_menu,
        "Сохранить матрицу...",
        "app.save"
    );


    g_menu_append(
        file_menu,
        "Выход",
        "app.exit"
    );


    g_menu_append_submenu(
        menu,
        "Файл",
        G_MENU_MODEL(file_menu)
    );


    // ========================================================
    // Инструменты
    // ========================================================

    GMenu* tools_menu =
        g_menu_new();


    g_menu_append(
        tools_menu,
        "Бинаризовать",
        "app.binarize"
    );


    // --------------------------------------------------------
    // Подменю "Предварительная обработка"
    // --------------------------------------------------------

    GMenu* preprocessing_menu =
        g_menu_new();


    g_menu_append(
        preprocessing_menu,
        "Инверсия",
        "app.invert"
    );


    g_menu_append(
        preprocessing_menu,
        "Удаление шума",
        "app.remove_noise"
    );


    g_menu_append(
        preprocessing_menu,
        "Утоньшение линий",
        "app.thinning"
    );


    g_menu_append_submenu(
        tools_menu,
        "Предварительная обработка",
        G_MENU_MODEL(preprocessing_menu)
    );


    g_menu_append(
        tools_menu,
        "Тест сегментации и привязки",
        "app.test"
    );

    g_menu_append(
        tools_menu,
        "Визуализация привязки",
        "app.visualize_association"
    );


    g_menu_append_submenu(
        menu,
        "Инструменты",
        G_MENU_MODEL(tools_menu)
    );


    // ========================================================
    // О программе
    // ========================================================

    GMenu* about_menu =
        g_menu_new();


    g_menu_append(
        about_menu,
        "О программе...",
        "app.about"
    );


    g_menu_append_submenu(
        menu,
        "О программе",
        G_MENU_MODEL(about_menu)
    );


    // ========================================================
    // Создаём GtkPopoverMenuBar
    // ========================================================

    GtkWidget* menu_bar =
        gtk_popover_menu_bar_new_from_model(
            G_MENU_MODEL(menu)
        );


    // --------------------------------------------------------
    // Освобождаем модели меню
    // --------------------------------------------------------

    g_object_unref(preprocessing_menu);
    g_object_unref(tools_menu);
    g_object_unref(file_menu);
    g_object_unref(about_menu);
    g_object_unref(menu);


    return menu_bar;
}
