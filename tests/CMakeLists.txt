# Регрессионные тесты кодировок (ROADMAP §3). Линкуют готовые таргеты qscint/uchardet,
# чтобы получить их PUBLIC-инклюды (rcglobal.h тянет qscilexer.h).
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

add_executable(test_cyrillic_encoding
    test_cyrillic_encoding.cpp
    ${PROJECT_SOURCE_DIR}/src/Encode.cpp)

set_target_properties(test_cyrillic_encoding PROPERTIES AUTOMOC ON)
target_compile_features(test_cyrillic_encoding PRIVATE cxx_std_17)

target_include_directories(test_cyrillic_encoding PRIVATE ${PROJECT_SOURCE_DIR}/src)

target_link_libraries(test_cyrillic_encoding PRIVATE
    qscint uchardet
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)

add_test(NAME CyrillicEncodingTest COMMAND test_cyrillic_encoding)
