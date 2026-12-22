# Вендоренный uchardet v0.0.8 (https://gitlab.freedesktop.org/uchardet/uchardet)
# Детектор кодировок Mozilla universalchardet с C API (uchardet.h).
# Лицензия: MPL 1.1 / GPL 2.0+ / LGPL 2.1+ (см. COPYING).
# Собирается статической библиотекой, как и qscint; CLI-инструмент не нужен.

cmake_minimum_required(VERSION 3.16)
project(uchardet CXX)

file(GLOB UCHARDET_SRC ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB UCHARDET_LANGMODELS ${CMAKE_CURRENT_SOURCE_DIR}/LangModels/*.cpp)

add_library(${PROJECT_NAME} STATIC ${UCHARDET_SRC} ${UCHARDET_LANGMODELS})

target_compile_definitions(${PROJECT_NAME} PRIVATE BUILDING_UCHARDET)
set_target_properties(${PROJECT_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})