cmake_minimum_required(VERSION 3.20)
project(Mathematics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)

find_package(Boost 1.70 REQUIRED)

add_executable(Mathematics
    src/main_gui.cpp
    src/gui/CalculatorTab.cpp
    src/gui/SequencesTab.cpp
    src/gui/Theme.cpp
    src/gui/ExprPad.cpp
    src/gui/Plot2DTab.cpp
    src/gui/Plot3DTab.cpp
    src/core/parser.cpp
)

target_include_directories(Mathematics PRIVATE src)
# Boost::headers — только include-пути, без линковки (multiprecision header-only)
target_link_libraries(Mathematics PRIVATE Qt6::Widgets Qt6::OpenGLWidgets Boost::headers)
