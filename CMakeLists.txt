cmake_minimum_required(VERSION 3.10)
project(ClientManager)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Находим библиотеку libpqxx
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED libpqxx)

# Создаем исполняемый файл
add_executable(client_manager 
    main.cpp
    client_manager.cpp
)

# MSVC по умолчанию может преобразовать русские строковые литералы в
# системную кодировку Windows. libpqxx/PostgreSQL ожидают UTF-8.
if(MSVC)
    target_compile_options(client_manager PRIVATE /utf-8)
endif()

# Подключаем библиотеки
target_link_libraries(client_manager 
    ${PQXX_LIBRARIES}
)

target_include_directories(client_manager PRIVATE 
    ${PQXX_INCLUDE_DIRS}
)
