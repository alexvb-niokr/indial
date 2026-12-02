#pragma once
#include <gtk/gtk.h>
#include "AppData.h"
GSimpleActionGroup* create_app_actions(AppData* app);
GtkWidget* create_preprocessing_menu(AppData* app);
