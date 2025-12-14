cmake_minimum_required(VERSION 3.10)
project(PhoneBook)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Поиск Qt6 или Qt5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Core)

# Источники
set(SOURCES
    main.cpp
    mainwindow.cpp
    contact.cpp
    phonebook.cpp
    validator.cpp
)

set(HEADERS
    mainwindow.h
    contact.h
    phonebook.h
    validator.h
)

set(FORMS
    mainwindow.ui
)

# Создаем исполняемый файл
add_executable(phonebook ${SOURCES} ${HEADERS} ${FORMS})

# Устанавливаем директории
target_include_directories(phonebook PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Линкуем с Qt
target_link_libraries(phonebook Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Core)
