cmake_minimum_required(VERSION 3.16)
project(ndd-compareplus)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets)

# Путь к исходникам главного NDD-проекта (источник pluginGl.h и qscint)
if(NOT DEFINED NDD_SOURCE_DIR)
    set(NDD_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
endif()

file(GLOB UI_SRC ${PROJECT_SOURCE_DIR}/*.ui)
file(GLOB SRC ${PROJECT_SOURCE_DIR}/*.cpp)
file(GLOB MOC_HEADER ${PROJECT_SOURCE_DIR}/*.h)

add_library(${PROJECT_NAME} SHARED ${SRC} ${UI_SRC} ${MOC_HEADER})

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)

# Исходники в UTF-8 (в таблице перевода есть русские строки)
target_compile_options(${PROJECT_NAME} PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${NDD_SOURCE_DIR}/src/include
    ${NDD_SOURCE_DIR}/src/qscint/src
    ${NDD_SOURCE_DIR}/src/qscint/src/Qsci
    ${NDD_SOURCE_DIR}/src/qscint/scintilla/src
    ${NDD_SOURCE_DIR}/src/qscint/scintilla/include
    ${NDD_SOURCE_DIR}/src/qscint/scintilla/lexlib
    ${NDD_SOURCE_DIR}/src/qscint/scintilla/boostregex
)

target_link_libraries(${PROJECT_NAME} PRIVATE qscint Qt5::Core Qt5::Gui Qt5::Widgets)

# Вывод плагина в каталог plugin/ рядом с исполняемым файлом
if(WIN32)
# $<1:...> — генераторное выражение: без него многоконфигурационные генераторы
# (Visual Studio) добавляют подкаталог конфигурации, и DLL уходит в bin/plugin/Release.
    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin/plugin>")
else()
    set_target_properties(${PROJECT_NAME} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin/plugin>")
endif()
