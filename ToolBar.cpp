#include "ToolBar.h"

GtkWidget* create_toolbar(
    AppData* app
)
{
    GtkWidget* toolbar =
        gtk_box_new(
            GTK_ORIENTATION_HORIZONTAL,
            6
        );

    gtk_widget_set_margin_top(
        toolbar,
        6
    );

    gtk_widget_set_margin_bottom(
        toolbar,
        6
    );

    gtk_widget_set_margin_start(
        toolbar,
        6
    );

    gtk_widget_set_margin_end(
        toolbar,
        6
    );


    // --------------------------------------------------------
    // Открыть
    // --------------------------------------------------------

    GtkWidget* open_button =
        gtk_button_new_from_icon_name("document-open-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(open_button),
        "app.open"
    );

    gtk_widget_set_size_request(
        open_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        open_button,
        "Открыть BMP"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        open_button
    );


    // --------------------------------------------------------
    // Сохранить
    // --------------------------------------------------------

    GtkWidget* save_button =
        gtk_button_new_from_icon_name("document-save-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(save_button),
        "app.save"
    );

    gtk_widget_set_size_request(
        save_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        save_button,
        "Сохранить матрицу"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        save_button
    );


    // --------------------------------------------------------
    // Бинаризовать
    // --------------------------------------------------------

    GtkWidget* binarize_button =
        gtk_button_new_from_icon_name("view-grid-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(binarize_button),
        "app.binarize"
    );

    gtk_widget_set_size_request(
        binarize_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        binarize_button,
        "Бинаризовать BMP"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        binarize_button
    );


    // --------------------------------------------------------
    // Инверсия
    // --------------------------------------------------------


    GtkWidget* invert_button =
        gtk_button_new_from_icon_name("view-refresh-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(invert_button),
        "app.invert"
    );

    gtk_widget_set_size_request(
        invert_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        invert_button,
        "Инверсия"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        invert_button
    );


    // --------------------------------------------------------
    // Удаление шума
    // --------------------------------------------------------


    GtkWidget* remove_noise_button =
        gtk_button_new_from_icon_name("edit-clear-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(remove_noise_button),
        "app.remove_noise"
    );

    gtk_widget_set_size_request(
        remove_noise_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        remove_noise_button,
        "Удаление шума"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        remove_noise_button
    );
    


    // --------------------------------------------------------
    // Утоньшение
    // --------------------------------------------------------

    GtkWidget* thinning_button =
        gtk_button_new_from_icon_name("edit-select-all-symbolic");

    gtk_actionable_set_action_name(
        GTK_ACTIONABLE(thinning_button),
        "app.thinning"
    );

    gtk_widget_set_size_request(
        thinning_button,
        40,
        40
    );

    gtk_widget_set_tooltip_text(
        thinning_button,
        "Утоньшение"
    );

    gtk_box_append(
        GTK_BOX(toolbar),
        thinning_button
    );


    return toolbar;
}
