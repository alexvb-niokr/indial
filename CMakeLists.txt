cmake_minimum_required(VERSION 3.20)
project(MyGtkApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GTK_ROOT "C:/gtk-build/gtk/x64/release")
set(PKG_CONFIG_EXECUTABLE "${GTK_ROOT}/bin/pkgconf.exe")
set(ENV{PKG_CONFIG_PATH} "${GTK_ROOT}/lib/pkgconfig")

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

add_executable(MyGtkApp
    main.cpp
    MainWindow.cpp
    MainMenu.cpp
    ToolBar.cpp
    AppActions.cpp
    AboutDialog.cpp
    FileOperations.cpp
    ImageDisplay.cpp
    ImageProcessing.cpp
    BmpImage.cpp
    BinaryImage.cpp
    ComponentAnalyzer.cpp
    TextGrouper.cpp
    CurveExtractor.cpp
    LabelAssigner.cpp
    RecognitionData.cpp
    AssociationVisualization.cpp
)

target_link_libraries(MyGtkApp PRIVATE PkgConfig::GTK4)

add_custom_command(TARGET MyGtkApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${GTK_ROOT}/bin"
        "$<TARGET_FILE_DIR:MyGtkApp>"
)

# Копирование логотипов в каталог рядом с MyGtkApp.exe
add_custom_command(TARGET MyGtkApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:MyGtkApp>/resources"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resources/logo_small.png"
        "$<TARGET_FILE_DIR:MyGtkApp>/resources/logo_small.png"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resources/logo_large.png"
        "$<TARGET_FILE_DIR:MyGtkApp>/resources/logo_large.png"
)
