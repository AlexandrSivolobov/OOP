cmake_minimum_required(VERSION 3.28)
project(PhoneBook)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Явно указываем путь к Qt
list(APPEND CMAKE_PREFIX_PATH "D:/Qt/6.10.1/mingw_64")

# Поиск Qt6 с модулем Sql
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Sql)

# Источники (файлы в корне проекта, без папки src)
set(SOURCES
    main.cpp
    mainwindow.cpp
    contact.cpp
    phonebook.cpp
    validator.cpp
    database.cpp
)

set(HEADERS
    mainwindow.h
    contact.h
    phonebook.h
    validator.h
    database.h
)

set(FORMS
    mainwindow.ui
)

# Создаем исполняемый файл
add_executable(phonebook ${SOURCES} ${HEADERS} ${FORMS})

# Линкуем с Qt (включая Sql)
target_link_libraries(phonebook Qt6::Widgets Qt6::Core Qt6::Sql)
