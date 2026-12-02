#include <gtk/gtk.h>
#include "MainWindow.h"

int main(
    int argc,
    char* argv[]
)
{
    GtkApplication* application =
        gtk_application_new(
            "com.example.MyGtkApp",
            G_APPLICATION_DEFAULT_FLAGS
        );


    g_signal_connect(
        application,
        "activate",
        G_CALLBACK(activate),
        nullptr
    );


    int status =
        g_application_run(
            G_APPLICATION(application),
            argc,
            argv
        );


    g_object_unref(application);


    return status;
}
