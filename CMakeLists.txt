cmake_minimum_required(VERSION 3.16)
project(NotePad-- VERSION 2.1.0)

option(PLUGIN_EN "Собрать без поддержки плагинов (определяет NO_PLUGIN=1)" OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# RPATH для Linux
if(CMAKE_HOST_UNIX AND NOT APPLE)
    set(CMAKE_SKIP_BUILD_RPATH FALSE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
endif()

# --- Единая точка выбора Qt ---
list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(QtVersionSetup)

# --- Генерация .qm из .ts ---
if(TARGET Qt6::lrelease)
    get_target_property(LRELEASE_EXECUTABLE Qt6::lrelease IMPORTED_LOCATION)
endif()
if(NOT LRELEASE_EXECUTABLE)
    if(Qt6Core_DIR)
        get_filename_component(QT_INSTALL_ROOT "${Qt6Core_DIR}/../../.." ABSOLUTE)
    endif()
    find_program(LRELEASE_EXECUTABLE
        NAMES lrelease lrelease-qt6
        HINTS "${QT_INSTALL_ROOT}/bin")
endif()

if(LRELEASE_EXECUTABLE)
    file(GLOB APP_TS_FILES ${PROJECT_SOURCE_DIR}/src/*.ts)
    foreach(TS_FILE ${APP_TS_FILES})
        get_filename_component(TS_BASENAME ${TS_FILE} NAME_WE)
        set(QM_FILE ${PROJECT_SOURCE_DIR}/src/${TS_BASENAME}.qm)
        add_custom_command(
            OUTPUT ${QM_FILE}
            COMMAND ${LRELEASE_EXECUTABLE} ${TS_FILE} -qm ${QM_FILE}
            DEPENDS ${TS_FILE}
            COMMENT "lrelease: ${TS_BASENAME}.ts"
            VERBATIM)
        list(APPEND APP_QM_FILES ${QM_FILE})
    endforeach()
endif()

# --- Подкаталоги ---
add_subdirectory(${PROJECT_SOURCE_DIR}/src/qscint)
add_subdirectory(${PROJECT_SOURCE_DIR}/src/uchardet)
#add_subdirectory(${PROJECT_SOURCE_DIR}/src/plugin/helloworld)

if(NOT PLUGIN_EN)
    set(NDD_SOURCE_DIR ${PROJECT_SOURCE_DIR})
    add_subdirectory(${PROJECT_SOURCE_DIR}/src/plugin/ndd-jstool)
    add_subdirectory(${PROJECT_SOURCE_DIR}/src/plugin/ndd-xmltool)
    add_subdirectory(${PROJECT_SOURCE_DIR}/src/plugin/ndd-compareplus)
    add_subdirectory(${PROJECT_SOURCE_DIR}/src/plugin/ndd-edi)
endif()

if(PLUGIN_EN)
    add_definitions(-DNO_PLUGIN=1)
endif()

if(CMAKE_HOST_WIN32)
    add_definitions(-D_UNICODE -DUNICODE)
endif()

# --- Исходники ---
file(GLOB UI_SRC ${PROJECT_SOURCE_DIR}/src/*.ui)
list(APPEND UI_SRC ${PROJECT_SOURCE_DIR}/src/cceditor/ccnotepad.ui)

aux_source_directory(${PROJECT_SOURCE_DIR}/src         SRC)
aux_source_directory(${PROJECT_SOURCE_DIR}/src/cceditor SRC)

if(CMAKE_HOST_WIN32)
    list(APPEND WIN_RCS ${PROJECT_SOURCE_DIR}/src/RealCompareToMinGw.rc)
    add_executable(${PROJECT_NAME} WIN32
        ${WIN_RCS} ${SRC} ${UI_SRC} ${APP_QM_FILES}
        ${PROJECT_SOURCE_DIR}/src/RealCompare.qrc)
else()
    add_executable(${PROJECT_NAME}
        ${SRC} ${UI_SRC} ${APP_QM_FILES}
        ${PROJECT_SOURCE_DIR}/src/RealCompare.qrc)
endif()

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/cceditor
    ${PROJECT_SOURCE_DIR}/src/qscint/src
    ${PROJECT_SOURCE_DIR}/src/qscint/src/Qsci
    ${PROJECT_SOURCE_DIR}/src/qscint/scintilla/src
    ${PROJECT_SOURCE_DIR}/src/qscint/scintilla/include
    ${PROJECT_SOURCE_DIR}/src/qscint/scintilla/lexlib
    ${PROJECT_SOURCE_DIR}/src/qscint/scintilla/boostregex
)

target_compile_features(${PROJECT_NAME} PRIVATE ${NDD_QT_MIN_STD})
target_link_libraries(${PROJECT_NAME} PRIVATE qscint uchardet ${NDD_QT_LIBS})

# Шаблоны цветовых тем приложение читает из <appDir>/themes
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/src/themes"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/themes"
    COMMENT "Копирование themes рядом с бинарником")

# Хелпер сохранения с правами root: кладём рядом с exe (для локального запуска
# из каталога сборки; при install ставится в libexec/notepad--)
if(CMAKE_HOST_UNIX)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${PROJECT_SOURCE_DIR}/src/linux/ndd-root-save"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ndd-root-save"
        # cmake -E chmod недоступен в этом CMake (Gentoo) — chmod через env
        COMMAND ${CMAKE_COMMAND} -E env chmod 755
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ndd-root-save")
endif()

# Windows: хелпер сохранения с правами администратора (UAC), аналог ndd-root-save
# под Linux. Нативный Win32, без Qt; кладётся рядом с exe и ставится вместе с ним.
if(CMAKE_HOST_WIN32)
    add_executable(ndd-root-save src/windows/ndd-root-save.cpp)
    target_compile_features(ndd-root-save PRIVATE cxx_std_17)
    # Хелпер должен собраться до POST_BUILD-копии рядом с exe
    add_dependencies(${PROJECT_NAME} ndd-root-save)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:ndd-root-save>"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ndd-root-save.exe"
        COMMENT "Копирование ndd-root-save.exe рядом с exe")
endif()

# --- Тесты (QTest + CTest) ---
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(${PROJECT_SOURCE_DIR}/tests)
endif()

# --- Установка и CPack ---
if(CMAKE_HOST_UNIX)
    install(TARGETS ${PROJECT_NAME} DESTINATION "bin")
    # Относительный DESTINATION уважает CMAKE_INSTALL_PREFIX (staging для CPack/ebuild)
    install(DIRECTORY ${PROJECT_SOURCE_DIR}/src/linux/usr/share DESTINATION ".")
    install(DIRECTORY ${PROJECT_SOURCE_DIR}/src/themes DESTINATION "bin")

    # Плагины и справочник EDI: приложение ищет их в <appDir>/plugin (appDir = bin)
    if(NOT PLUGIN_EN)
        install(DIRECTORY "${CMAKE_BINARY_DIR}/bin/plugin/" DESTINATION "bin/plugin"
            FILES_MATCHING PATTERN "*.so")
        if(EXISTS "${PROJECT_SOURCE_DIR}/src/plugin/ndd-edi/NppEdiAnalyzer.db")
            install(FILES "${PROJECT_SOURCE_DIR}/src/plugin/ndd-edi/NppEdiAnalyzer.db"
                DESTINATION "bin/plugin")
        endif()
    endif()

    # Сохранение с правами root через pkexec: хелпер + polkit-политика
    install(PROGRAMS ${PROJECT_SOURCE_DIR}/src/linux/ndd-root-save
        DESTINATION "libexec/notepad--")
    install(FILES ${PROJECT_SOURCE_DIR}/src/linux/com.notepadndd.ndd.policy
        DESTINATION "share/polkit-1/actions")

    include(${PROJECT_SOURCE_DIR}/cmake/deb_package_config.cmake)
    include(CPack)
elseif(CMAKE_HOST_WIN32)
    install(TARGETS ${PROJECT_NAME} DESTINATION "/")
    # Хелпер сохранения с правами администратора — рядом с exe (NSIS пакует всё дерево)
    install(TARGETS ndd-root-save DESTINATION "/")
    install(DIRECTORY ${PROJECT_SOURCE_DIR}/src/themes DESTINATION "/")
    if(EXISTS "${CMAKE_BINARY_DIR}/bin")
        install(DIRECTORY "${CMAKE_BINARY_DIR}/bin/"
            DESTINATION "/"
            PATTERN "Release" EXCLUDE
            PATTERN "Debug" EXCLUDE)
    endif()

    if(NOT PLUGIN_EN)
        if(EXISTS "${CMAKE_BINARY_DIR}/bin/plugin/Release")
            file(GLOB _plugin_dlls "${CMAKE_BINARY_DIR}/bin/plugin/Release/*.dll")
            if(_plugin_dlls)
                install(FILES ${_plugin_dlls} DESTINATION "plugin")
            endif()
        endif()
    endif()
    # windeployqt (Qt6)
    if(TARGET Qt6::qmake)
        get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    else()
        find_program(_qmake_exe NAMES qmake6 qmake-qt6 HINTS "${QT_INSTALL_ROOT}/bin")
    endif()
    if(_qmake_exe)
        get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
        get_filename_component(_qt_root   "${_qt_bin_dir}/.." ABSOLUTE)
    endif()
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt-qt6 windeployqt6 windeployqt
        HINTS "${_qt_bin_dir}")

    if(WINDEPLOYQT_EXECUTABLE AND EXISTS "${WINDEPLOYQT_EXECUTABLE}")
        install(CODE "
            message(STATUS \"Запуск windeployqt для \${CMAKE_INSTALL_PREFIX}/NotePad--.exe\")
            execute_process(
                COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
                    --release --no-translations --no-compiler-runtime
                    --no-system-d3d-compiler --no-opengl-sw
                    \"\${CMAKE_INSTALL_PREFIX}/NotePad--.exe\"
                WORKING_DIRECTORY \"\${CMAKE_INSTALL_PREFIX}\"
                RESULT_VARIABLE _wd_result)
            if(NOT _wd_result EQUAL 0)
                message(FATAL_ERROR \"windeployqt завершился с ошибкой: \${_wd_result}\")
            endif()
        ")
    else()
        message(WARNING "windeployqt не найден. Qt-зависимости не будут скопированы.")
    endif()

    # ndd-edi: QtSql + qsqlite
    set(_SQL_DLL_NAME "Qt6Sql.dll")
    set(_SQL_DRV_NAME "qsqlite.dll")

    if(EXISTS "${_qt_bin_dir}/${_SQL_DLL_NAME}")
        install(FILES "${_qt_bin_dir}/${_SQL_DLL_NAME}" DESTINATION "/")
    else()
        message(WARNING "${_SQL_DLL_NAME} не найден в ${_qt_bin_dir}")
    endif()

    if(EXISTS "${_qt_root}/plugins/sqldrivers/${_SQL_DRV_NAME}")
        install(FILES "${_qt_root}/plugins/sqldrivers/${_SQL_DRV_NAME}" DESTINATION "sqldrivers")
    else()
        message(WARNING "${_SQL_DRV_NAME} не найден в ${_qt_root}/plugins/sqldrivers")
    endif()

    if(EXISTS "${PROJECT_SOURCE_DIR}/src/plugin/ndd-edi/NppEdiAnalyzer.db")
        install(FILES "${PROJECT_SOURCE_DIR}/src/plugin/ndd-edi/NppEdiAnalyzer.db" DESTINATION "plugin")
    endif()

    set(CPACK_PACKAGE_NAME          "NotePad--")
    set(CPACK_PACKAGE_DESCRIPTION   "NotePad--")
    set(CPACK_PACKAGE_COPYRIGHT     "Copyright by brooklyn(c) 2026")
    set(CPACK_PACKAGE_VERSION       "2.1.0")
    set(CPACK_PACKAGE_VERSION_MAJOR "2")
    set(CPACK_PACKAGE_VERSION_MINOR "1")
    set(CPACK_PACKAGE_VERSION_PATCH "0")
    include(${PROJECT_SOURCE_DIR}/cmake/nsis_package_config.cmake)
    include(CPack)
endif()