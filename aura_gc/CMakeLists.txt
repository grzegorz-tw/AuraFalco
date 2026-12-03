
cmake_minimum_required(VERSION 3.20)

project(Aura_GC
    VERSION 0.0.1
    DESCRIPTION "Aura Ground Control"
    LANGUAGES C CXX
)

# Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    Network
    Multimedia
)

qt_standard_project_setup(REQUIRES 6.5)

# Executable
qt_add_executable(aura_gc
    src/main.cpp
)

# QML
qt_add_qml_module(aura_gc
    URI AuraGC
    VERSION 1.0
    QML_FILES
        src/Main.qml
)

# Common library
add_subdirectory(../common)

# Include directories
target_include_directories(aura_gc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Qt and common libraries
target_link_libraries(aura_gc PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::Multimedia
)
