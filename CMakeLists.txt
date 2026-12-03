cmake_minimum_required(VERSION 3.20)
# При выпуске новой версии меняйте только эту строку (см. RELEASE.md).
project(Mathematics VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)

# --- Boost (нужен только multiprecision, он header-only) ---
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

find_package(Boost 1.70 QUIET)

if(Boost_FOUND)
    if(TARGET Boost::headers)
        set(MATH_BOOST_TARGET Boost::headers)
    elseif(TARGET Boost::boost)
        set(MATH_BOOST_TARGET Boost::boost)
    else()
        add_library(math_boost_headers INTERFACE)
        target_include_directories(math_boost_headers SYSTEM INTERFACE ${Boost_INCLUDE_DIRS})
        set(MATH_BOOST_TARGET math_boost_headers)
    endif()
else()
    message(STATUS "Boost не найден — скачиваю заголовки 1.88.0 (~160 МБ, один раз)")
    include(FetchContent)
    FetchContent_Declare(
        boost_headers
        URL https://archives.boost.io/release/1.88.0/source/boost_1_88_0.tar.gz
        TIMEOUT 900
        SOURCE_SUBDIR cmake/unused   # не добавлять Boost в сборку как подпроект
    )
    FetchContent_MakeAvailable(boost_headers)

    add_library(math_boost_headers INTERFACE)
    target_include_directories(math_boost_headers SYSTEM INTERFACE "${boost_headers_SOURCE_DIR}")
    set(MATH_BOOST_TARGET math_boost_headers)
endif()

add_executable(Mathematics
    src/main_gui.cpp
    src/gui/CalculatorTab.cpp
    src/gui/SequencesTab.cpp
    src/gui/Theme.cpp
    src/gui/ExprPad.cpp
    src/gui/Plot2DTab.cpp
    src/gui/Plot3DTab.cpp
    src/core/parser.cpp
    src/core/numerics.cpp
)

target_include_directories(Mathematics PRIVATE src)
target_compile_definitions(Mathematics PRIVATE MATH_VERSION="${PROJECT_VERSION}")

# Boost нужен только заголовочно (multiprecision), линковать нечего.
target_link_libraries(Mathematics PRIVATE Qt6::Widgets Qt6::OpenGLWidgets ${MATH_BOOST_TARGET})

# MSVC без /utf-8 читает исходники в системной кодировке и портит кириллицу.
if(MSVC)
    target_compile_options(Mathematics PRIVATE /utf-8)
endif()
