cmake_minimum_required(VERSION 3.16)
project(Mathematics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

if(DEFINED ENV{BOOST_ROOT})
    target_include_directories(Mathematics PRIVATE $ENV{BOOST_ROOT}/include)
endif()

add_executable(Mathematics
    src/main_gui.cpp
    src/gui/CalculatorTab.cpp
    src/gui/SequencesTab.cpp
    src/core/parser.cpp
)

target_include_directories(Mathematics PRIVATE src)
target_link_libraries(Mathematics PRIVATE Qt6::Widgets Boost::boost)