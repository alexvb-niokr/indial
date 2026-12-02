#include "AboutDialog.h"

void show_about(
    AppData* app
)
{
    GtkWidget* dialog =
        gtk_about_dialog_new();


    GError* error = nullptr;

    GdkTexture* logo = gdk_texture_new_from_filename(
        "resources/logo_large.png",
        &error
    );

    if (logo != nullptr)
    {
        gtk_about_dialog_set_logo(
            GTK_ABOUT_DIALOG(dialog),
            GDK_PAINTABLE(logo)
        );

        g_object_unref(logo);
    }
    else
    {
        g_warning(
            "Не удалось загрузить логотип: %s",
            error ? error->message : "неизвестная ошибка"
        );

        g_clear_error(&error);
    }


    gtk_window_set_transient_for(
        GTK_WINDOW(dialog),
        GTK_WINDOW(app->window)
    );


    gtk_window_set_modal(
        GTK_WINDOW(dialog),
        TRUE
    );


    gtk_about_dialog_set_program_name(
        GTK_ABOUT_DIALOG(dialog),
        "ИНДИАЛ: ИНтеллектуализированный ДИАЛоговый\nобработчик BMP-изображений"
    );


    gtk_about_dialog_set_version(
        GTK_ABOUT_DIALOG(dialog),
        "V 2.0"
    );


    /*gtk_about_dialog_set_comments(
        GTK_ABOUT_DIALOG(dialog),
        "Программа для загрузки, "
        "бинаризации и предварительной "
        "обработки BMP-изображений."
    );*/


    gtk_about_dialog_set_website(
        GTK_ABOUT_DIALOG(dialog),
        "https://github.com/alexvb-niokr/indial"
    );


    gtk_about_dialog_set_website_label(
        GTK_ABOUT_DIALOG(dialog),
        "GitHub"
    );


    gtk_window_present(
        GTK_WINDOW(dialog)
    );
}
