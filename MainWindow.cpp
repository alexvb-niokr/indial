#include "MainWindow.h"
#include "AppData.h"
#include "AppActions.h"
#include "MainMenu.h"
#include "ToolBar.h"

// Создание логотипа и названия приложения
static GtkWidget* create_app_brand()
{
    GtkWidget* box = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL,
        10
    );

    // Выравнивание содержимого по левому краю
   
    //gtk_widget_set_hexpand(box, FALSE);
    //gtk_widget_set_halign(box, GTK_ALIGN_START);

    /*GtkWidget* image = gtk_image_new_from_file(
        "resources/logo_small.png"
    );

    gtk_image_set_pixel_size(
        GTK_IMAGE(image),
        40
    );*/

    GtkWidget* label = gtk_label_new("ИНДИАЛ: программа предварительной обработки BMP-изображений и подготовки данных для моделирования");

    gtk_widget_set_valign(
        label,
        GTK_ALIGN_CENTER
    );

    //gtk_box_append(GTK_BOX(box), image);
    gtk_box_append(GTK_BOX(box), label);

    return box;
}

void activate(
    GtkApplication* application,
    gpointer user_data
)
{
    auto* app =
        new AppData();


    // --------------------------------------------------------
    // Главное окно
    // --------------------------------------------------------

    app->window =
        gtk_application_window_new(
            application
        );


    gtk_window_set_title(
        GTK_WINDOW(app->window),
        "BMP Image Processor"
    );


    gtk_window_set_default_size(
        GTK_WINDOW(app->window),
        1000,
        700
    );

    GtkWidget* header = gtk_header_bar_new();

    gtk_header_bar_set_title_widget(
        GTK_HEADER_BAR(header),
        create_app_brand()
    );

    gtk_window_set_titlebar(
        GTK_WINDOW(app->window),
        header
    );


    // --------------------------------------------------------
    // Actions приложения
    // --------------------------------------------------------

    GSimpleActionGroup* actions =
        create_app_actions(app);


    gtk_widget_insert_action_group(
        app->window,
        "app",
        G_ACTION_GROUP(actions)
    );


    g_object_unref(actions);


    // --------------------------------------------------------
    // Главный контейнер
    // --------------------------------------------------------

    GtkWidget* main_box =
        gtk_box_new(
            GTK_ORIENTATION_VERTICAL,
            0
        );


    gtk_window_set_child(
        GTK_WINDOW(app->window),
        main_box
    );


    // --------------------------------------------------------
    // Главное меню
    // --------------------------------------------------------

    GtkWidget* menu_bar =
        create_main_menu(app);


    gtk_box_append(
        GTK_BOX(main_box),
        menu_bar
    );


    // --------------------------------------------------------
    // Панель кнопок
    // --------------------------------------------------------

    GtkWidget* toolbar =
        create_toolbar(app);


    gtk_box_append(
        GTK_BOX(main_box),
        toolbar
    );


    // --------------------------------------------------------
    // Область предпросмотра
    // --------------------------------------------------------

    app->scrolled =
        gtk_scrolled_window_new();


    gtk_widget_set_hexpand(
        app->scrolled,
        TRUE
    );


    gtk_widget_set_vexpand(
        app->scrolled,
        TRUE
    );


    gtk_box_append(
        GTK_BOX(main_box),
        app->scrolled
    );


    // --------------------------------------------------------
    // GtkPicture
    // --------------------------------------------------------

    app->picture =
        gtk_picture_new();


    gtk_picture_set_can_shrink(
        GTK_PICTURE(app->picture),
        TRUE
    );


    gtk_picture_set_content_fit(
        GTK_PICTURE(app->picture),
        GTK_CONTENT_FIT_CONTAIN
    );


    gtk_widget_set_hexpand(
        app->picture,
        TRUE
    );


    gtk_widget_set_vexpand(
        app->picture,
        TRUE
    );


    gtk_scrolled_window_set_child(
        GTK_SCROLLED_WINDOW(app->scrolled),
        app->picture
    );


    // --------------------------------------------------------
    // Status bar
    // --------------------------------------------------------

    app->statusLabel =
        gtk_label_new(
            "Готово"
        );


    gtk_label_set_xalign(
        GTK_LABEL(app->statusLabel),
        0.0f
    );


    gtk_widget_set_margin_start(
        app->statusLabel,
        8
    );


    gtk_widget_set_margin_end(
        app->statusLabel,
        8
    );


    gtk_widget_set_margin_top(
        app->statusLabel,
        4
    );


    gtk_widget_set_margin_bottom(
        app->statusLabel,
        4
    );


    gtk_box_append(
        GTK_BOX(main_box),
        app->statusLabel
    );


    // --------------------------------------------------------
    // Показываем окно
    // --------------------------------------------------------

    gtk_window_present(
        GTK_WINDOW(app->window)
    );
}