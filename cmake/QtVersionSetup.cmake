# cmake/QtVersionSetup.cmake
# Единая точка выбора Qt. Вызывается один раз в корневом CMakeLists.txt.
# Проект собирается только под Qt6 (Qt5-ветка удалена).

set(QT_VERSION_MAJOR 6 CACHE INTERNAL "" FORCE)

find_package(Qt6 REQUIRED COMPONENTS
    Core Gui Widgets Concurrent Network PrintSupport
    Xml Sql LinguistTools)
set(NDD_QT_LIBS
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Concurrent
    Qt6::Network Qt6::PrintSupport Qt6::Xml Qt6::Sql)
set(NDD_QT_MIN_STD cxx_std_17)
