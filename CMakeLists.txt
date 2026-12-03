cmake_minimum_required(VERSION 3.20)
project(Mathematics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# --- Boost через FetchContent ---
include(FetchContent)

# Нам нужен только multiprecision (cpp_int), не весь Boost
set(BOOST_INCLUDE_LIBRARIES multiprecision)
set(BOOST_ENABLE_CMAKE ON)

FetchContent_Declare(
    Boost
    GIT_REPOSITORY https://github.com/boostorg/boost.git
    GIT_TAG boost-1.84.0
    GIT_SHALLOW TRUE          # не тянем всю историю Boost
    GIT_PROGRESS TRUE
    CMAKE_ARGS
        -DBOOST_INCLUDE_LIBRARIES=${BOOST_INCLUDE_LIBRARIES}
        -DBOOST_ENABLE_CMAKE=ON
        -DBUILD_TESTING=OFF   # не собираем тесты Boost — это долго
)
FetchContent_MakeAvailable(Boost)

add_executable(Mathematics
    src/main_gui.cpp
    src/gui/CalculatorTab.cpp
    src/gui/SequencesTab.cpp
    src/core/parser.cpp
)

target_include_directories(Mathematics PRIVATE src)
target_link_libraries(Mathematics PRIVATE Qt6::Widgets Boost::multiprecision)