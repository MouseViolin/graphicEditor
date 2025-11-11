cmake_minimum_required(VERSION 3.16)

project(graphicEditor VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/math/TransformMatrix.cpp
    src/graphics/GraphicObject.cpp
    src/graphics/PointObject.cpp
    src/graphics/LineObject.cpp
    src/graphics/GroupObject.cpp
    src/graphics/ManipulatorGizmo.cpp
    src/interaction/InteractionManager.cpp
    src/ui/CustomGraphicsView.cpp
    src/ui/CustomGraphicsScene.cpp
    src/ui/TrimetricProjectionWindow.cpp
    src/ui/MainWindow.cpp
    src/ui/CreatePointDialog.cpp
    src/ui/CreateLineDialog.cpp
    src/ui/TransformSlidersDialog.cpp
    src/ui/RotateDialog.cpp
    src/ui/ScaleDialog.cpp
    src/ui/MirrorDialog.cpp
)

# Заголовочные файлы
set(HEADERS
    src/math/TransformMatrix.h
    src/graphics/GraphicObject.h
    src/graphics/Point3D.h
    src/graphics/PointObject.h
    src/graphics/LineObject.h
    src/graphics/GroupObject.h
    src/graphics/ManipulatorGizmo.h
    src/interaction/InteractionManager.h
    src/ui/CustomGraphicsView.h
    src/ui/CustomGraphicsScene.h
    src/ui/TrimetricProjectionWindow.h
    src/ui/MainWindow.h
    src/ui/CreatePointDialog.h
    src/ui/CreateLineDialog.h
    src/ui/TransformSlidersDialog.h
    src/ui/RotateDialog.h
    src/ui/ScaleDialog.h
    src/ui/MirrorDialog.h
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(graphicEditor
        MANUAL_FINALIZATION
        ${SOURCES}
        ${HEADERS}
    )
else()
    if(ANDROID)
        add_library(graphicEditor SHARED
            ${SOURCES}
        )
    else()
        add_executable(graphicEditor
            ${SOURCES}
        )
    endif()
endif()

target_link_libraries(graphicEditor PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# Настройки для macOS
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.graphicEditor)
endif()
set_target_properties(graphicEditor PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS graphicEditor
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(graphicEditor)
endif()