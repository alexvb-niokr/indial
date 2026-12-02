#include "AppActions.h"
#include "AboutDialog.h"
#include "FileOperations.h"
#include "ImageDisplay.h"
#include "ImageProcessing.h"
#include <cstdio>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <algorithm>
#include "ComponentAnalyzer.h"
#include "TextGrouper.h"
#include "CurveExtractor.h"
#include "LabelAssigner.h"
#include "AssociationVisualization.h"

static void on_open_clicked(
    GtkButton* button,
    gpointer user_data
)
{
    AppData* app =
        static_cast<AppData*>(user_data);

	open_bmp(app);
}

void on_open_action(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    open_bmp(app);
}

void on_binarize_clicked(
    GtkWidget* ,
    gpointer user_data
)
{
    AppData* app =
        static_cast<AppData*>(user_data);

    binarize_image(app);
}

void on_binarize_action(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    binarize_image(app);
}

void on_invert_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    invert_image(app);
}

void on_thinning_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    thin_image(app);
}

static void on_visualize_association_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData)
{
    auto* app = static_cast<AppData*>(userData);
    const int width = app->binaryImage.width();
    const int height = app->binaryImage.height();

    if (width <= 0 || height <= 0) {
        set_status(app, "Сначала загрузите и бинаризуйте изображение");
        return;
    }

    // Повторное нажатие возвращает обычное бинарное изображение.
    if (app->showingAssociationVisualization) {
        show_binary_image(app);
        app->showingAssociationVisualization = false;
        set_status(app, "Показано бинарное изображение");
        return;
    }

    std::vector<std::uint8_t> foreground(
        static_cast<std::size_t>(width) * height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            foreground[static_cast<std::size_t>(y) * width + x] =
                app->binaryImage.get(x, y) != 0 ? 1 : 0;

    const auto analysis = ComponentAnalyzer::analyze(width, height, foreground);
    const auto grouping = TextGrouper::group(analysis);
    auto curves = CurveExtractor::extract(analysis, grouping.lineComponentIds);
    const auto assignments = LabelAssigner::assign(
        grouping.groups, curves, grouping.estimatedGlyphHeight);

    app->recognitionData = RecognitionData::build(
        analysis, grouping, curves, assignments, foreground);
    app->hasRecognitionData = true;

    const auto pixels = create_association_overlay(
        app->binaryImage, curves, grouping.groups, assignments);

    if (pixels.empty()) {
        set_status(app, "Не удалось сформировать визуализацию");
        return;
    }

    show_rgba_image(app, width, height, pixels);
    app->showingAssociationVisualization = true;
}

void on_test_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    auto* app = static_cast<AppData*>(userData);
    const int width = app->binaryImage.width();
    const int height = app->binaryImage.height();

    // Тест выполняется на текущем бинарном изображении.
    if (width <= 0 || height <= 0) {
        g_print("[TEST] Нет бинарного изображения. Сначала загрузите и бинаризуйте файл.\n");
        set_status(app, "Для теста сначала загрузите и бинаризуйте изображение");
        return;
    }

    g_print("\n============================================================\n");
    g_print("ТЕСТ: СЕГМЕНТАЦИЯ -> ГРУППИРОВКА -> ПРИВЯЗКА -> СОРТИРОВКА\n");
    g_print("Размер изображения: %d x %d\n", width, height);

    // 1. Подготавливаем бинарную маску foreground из BinaryImage.
    std::vector<std::uint8_t> foreground(
        static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto index = static_cast<std::size_t>(y) * width + x;
            foreground[index] = app->binaryImage.get(x, y) != 0 ? 1 : 0;
        }
    }

    // 2. Находим отдельные связные компоненты.
    const auto components = ComponentAnalyzer::analyze(width, height, foreground);

    // 3. Группируем компоненты в целые надписи и выделяем компоненты линий.
    const auto grouping = TextGrouper::group(components);

    // 4. Строим геометрию кривых и привязываем к ним надписи.
    auto curves = CurveExtractor::extract(components, grouping.lineComponentIds);
    const auto assignments = LabelAssigner::assign(
        grouping.groups, curves, grouping.estimatedGlyphHeight);

    // 5. Формируем индексируемую структуру для будущего распознавания.
    app->recognitionData = RecognitionData::build(
        components, grouping, curves, assignments, foreground);
    app->hasRecognitionData = true;

    const auto& data = app->recognitionData;
    g_print("\nИТОГ АНАЛИЗА\n");
    g_print("  Компонентов: %zu\n", data.components().size());
    g_print("  Надписей:    %zu\n", data.texts().size());
    g_print("  Кривых:      %zu\n", data.curves().size());

    // 6. Проходим по каждой кривой. textsForCurve() уже возвращает
    //    только однозначно назначенные надписи в порядке слева направо.
    g_print("\n========== КРИВЫЕ И НАДПИСИ СЛЕВА НАПРАВО ==========" "\n");

    for (const auto& curve : data.curves()) {
        g_print("\nКРИВАЯ ID=%d | исходный компонент=%d | пикселей линии=%zu | точек оси=%zu\n",
            curve.id, curve.sourceComponentId,
            curve.pixels.size(), curve.centerline.size());

        const auto labels = data.textsForCurve(curve.id);
        if (labels.empty()) {
            g_print("  Однозначно привязанных надписей нет\n");
            continue;
        }

        for (std::size_t i = 0; i < labels.size(); ++i) {
            const auto& label = *labels[i];
            g_print("  [%zu] НАДПИСЬ ID=%d | bbox=(%d,%d)-(%d,%d) | размер=%dx%d | пикселей=%zu | компонентов=%zu | расстояние=%.2f\n",
                i + 1, label.id,
                label.minX, label.minY, label.maxX, label.maxY,
                label.maxX - label.minX + 1,
                label.maxY - label.minY + 1,
                label.pixels.size(), label.componentIds.size(), label.bestDistance);

            g_print("      Компоненты: ");
            for (int componentId : label.componentIds) {
                const auto* component = data.component(componentId);
                g_print("ID=%d", componentId);
                if (component)
                    g_print("(%zu px)", component->pixels.size());
                g_print(" ");
            }
            g_print("\n");
        }
    }

    // 7. Неоднозначные и непривязанные надписи выводим отдельно:
    //    они намеренно не попадают в список какой-либо кривой.
    g_print("\n========== НЕОДНОЗНАЧНЫЕ / НЕПРИВЯЗАННЫЕ НАДПИСИ ==========" "\n");
    bool hasUnassigned = false;
    for (const auto& label : data.texts()) {
        if (label.curveId < 0 || label.ambiguous) {
            hasUnassigned = true;
            g_print("НАДПИСЬ ID=%d | bbox=(%d,%d)-(%d,%d) | пикселей=%zu | компонентов=%zu | best=%.2f | second=%.2f | статус=%s\n",
                label.id, label.minX, label.minY, label.maxX, label.maxY,
                label.pixels.size(), label.componentIds.size(),
                label.bestDistance, label.secondBestDistance,
                label.ambiguous ? "НЕОДНОЗНАЧНАЯ" : "НЕ ПРИВЯЗАНА");
        }
    }
    if (!hasUnassigned)
        g_print("Таких надписей нет\n");

    g_print("\nТЕСТ ЗАВЕРШЁН. Надписи в списках кривых упорядочены слева направо.\n");
    g_print("============================================================\n");
    set_status(app, "Тест сегментации и привязки завершён; результат выведен в консоль");
}

void on_remove_noise_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    remove_noise(app);

}

static void on_about_activated(
    GSimpleAction* action,
    GVariant* parameter,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    show_about(app);
}

static void on_save_activated(
    GSimpleAction* action,
    GVariant* parameter,
    gpointer userData
)
{
    auto* app =
        static_cast<AppData*>(userData);

    save_matrix(app);
}

static void on_open_matrix_activated(
    GSimpleAction* action,
    GVariant* parameter,
    gpointer userData
)
{
    auto* app = static_cast<AppData*>(userData);

    open_matrix_file(app);
}

void on_exit_activated(
    GSimpleAction*,
    GVariant*,
    gpointer userData
)
{
    AppData* app =
        static_cast<AppData*>(userData);

    gtk_window_destroy(
        GTK_WINDOW(app->window)
    );
}

static void on_exit_clicked(
    GtkButton* button,
    gpointer user_data
)
{
    AppData* app =
        static_cast<AppData*>(user_data);


    gtk_window_destroy(
        GTK_WINDOW(app->window)
    );
}

GtkWidget* create_preprocessing_menu(AppData* app)
{
    GSimpleActionGroup* actionGroup =
        g_simple_action_group_new();

    GSimpleAction* invertAction =
        g_simple_action_new("invert", nullptr);

    g_signal_connect(
        invertAction,
        "activate",
        G_CALLBACK(on_invert_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actionGroup),
        G_ACTION(invertAction)
    );

    GSimpleAction* testAction =
        g_simple_action_new("test", nullptr);

    g_signal_connect(
        testAction,
        "activate",
        G_CALLBACK(on_test_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actionGroup),
        G_ACTION(testAction)
    );

    GSimpleAction* removeNoiseAction =
        g_simple_action_new(
            "remove_noise",
            nullptr
        );

    g_signal_connect(
        removeNoiseAction,
        "activate",
        G_CALLBACK(on_remove_noise_activated),
        app
    );



    g_action_map_add_action(
        G_ACTION_MAP(actionGroup),
        G_ACTION(removeNoiseAction)
    );

    GSimpleAction* thinningAction =
        g_simple_action_new(
            "thinning",
            nullptr
        );

    g_signal_connect(
        thinningAction,
        "activate",
        G_CALLBACK(on_thinning_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actionGroup),
        G_ACTION(thinningAction)
    );

    GMenu* menu = g_menu_new();

    g_menu_append(
        menu,
        "Инверсия",
        "preprocess.invert"
    );

    g_menu_append(
        menu,
        "Тест сегментации и привязки",
        "preprocess.test"
    );

    g_menu_append(
        menu,
        "Удаление шума",
        "preprocess.remove_noise"
    );

    g_menu_append(
        menu,
        "Утоньшение линий",
        "preprocess.thinning"
    );

    GtkWidget* menuButton =
        gtk_menu_button_new();

    gtk_menu_button_set_label(
        GTK_MENU_BUTTON(menuButton),
        "Предварительная обработка"
    );

    gtk_menu_button_set_menu_model(
        GTK_MENU_BUTTON(menuButton),
        G_MENU_MODEL(menu)
    );

    gtk_widget_insert_action_group(
        menuButton,
        "preprocess",
        G_ACTION_GROUP(actionGroup)
    );

    g_object_unref(menu);
    g_object_unref(invertAction);
    g_object_unref(testAction);
    g_object_unref(removeNoiseAction);
    g_object_unref(actionGroup);
    g_object_unref(thinningAction);

    return menuButton;
}

GSimpleActionGroup* create_app_actions(AppData* app)
{
    GSimpleActionGroup* actions =
        g_simple_action_group_new();

    // ---------------------------------------------------------
    // Открыть
    // ---------------------------------------------------------

    GSimpleAction* openAction =
        g_simple_action_new(
            "open",
            nullptr
        );

    g_signal_connect(
        openAction,
        "activate",
        G_CALLBACK(on_open_action),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(openAction)
    );

    GSimpleAction* exit_action =
        g_simple_action_new(
            "exit",
            nullptr
        );

    g_signal_connect(
        exit_action,
        "activate",
        G_CALLBACK(on_exit_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(exit_action)
    );

    GSimpleAction* saveAction =
        g_simple_action_new(
            "save",
            nullptr
        );

    g_signal_connect(
        saveAction,
        "activate",
        G_CALLBACK(on_save_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(saveAction)
    );

    GSimpleAction* openMatrixAction =
        g_simple_action_new(
            "open_matrix",
            nullptr
        );

    g_signal_connect(
        openMatrixAction,
        "activate",
        G_CALLBACK(on_open_matrix_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(openMatrixAction)
    );

    

    // ---------------------------------------------------------
    // Бинаризация
    // ---------------------------------------------------------

    GSimpleAction* binarizeAction =
        g_simple_action_new(
            "binarize",
            nullptr
        );

    g_signal_connect(
        binarizeAction,
        "activate",
        G_CALLBACK(on_binarize_action),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(binarizeAction)
    );

    // ---------------------------------------------------------
    // Инверсия
    // ---------------------------------------------------------

    GSimpleAction* invertAction =
        g_simple_action_new(
            "invert",
            nullptr
        );

    g_signal_connect(
        invertAction,
        "activate",
        G_CALLBACK(on_invert_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(invertAction)
    );

    // ---------------------------------------------------------
    // Удаление шума
    // ---------------------------------------------------------

    GSimpleAction* removeNoiseAction =
        g_simple_action_new(
            "remove_noise",
            nullptr
        );

    g_signal_connect(
        removeNoiseAction,
        "activate",
        G_CALLBACK(on_remove_noise_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(removeNoiseAction)
    );

    // ---------------------------------------------------------
    // Утоньшение
    // ---------------------------------------------------------

    GSimpleAction* thinningAction =
        g_simple_action_new(
            "thinning",
            nullptr
        );

    g_signal_connect(
        thinningAction,
        "activate",
        G_CALLBACK(on_thinning_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(thinningAction)
    );

    // ---------------------------------------------------------
    // Тест
    // ---------------------------------------------------------

    GSimpleAction* testAction =
        g_simple_action_new(
            "test",
            nullptr
        );

    g_signal_connect(
        testAction,
        "activate",
        G_CALLBACK(on_test_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(testAction)
    );

    // Визуализация привязки надписей к кривым
    GSimpleAction* visualizeAction =
        g_simple_action_new("visualize_association", nullptr);
    g_signal_connect(
        visualizeAction, "activate",
        G_CALLBACK(on_visualize_association_activated), app);
    g_action_map_add_action(
        G_ACTION_MAP(actions), G_ACTION(visualizeAction));

    GSimpleAction* about_action =
        g_simple_action_new(
            "about",
            nullptr
        );

    g_signal_connect(
        about_action,
        "activate",
        G_CALLBACK(on_about_activated),
        app
    );

    g_action_map_add_action(
        G_ACTION_MAP(actions),
        G_ACTION(about_action)
    );

    // ---------------------------------------------------------
    // Освобождение локальных ссылок
    // ---------------------------------------------------------

    g_object_unref(openAction);
    g_object_unref(binarizeAction);
    g_object_unref(invertAction);
    g_object_unref(removeNoiseAction);
    g_object_unref(thinningAction);
    g_object_unref(testAction);
    g_object_unref(openMatrixAction);
    g_object_unref(saveAction);
    g_object_unref(visualizeAction);

    return actions;
}
