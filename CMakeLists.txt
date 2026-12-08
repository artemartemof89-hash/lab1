cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(phonebook_core
    src/core/ContactValidator.cpp
    src/core/PhoneBookManager.cpp
    src/storage/FileContactRepository.cpp
)
target_include_directories(phonebook_core PUBLIC src)

add_executable(phonebook src/cli/main.cpp src/cli/ConsoleUI.cpp)
target_link_libraries(phonebook PRIVATE phonebook_core)

option(BUILD_GUI "Build the Qt Widgets application" OFF)
if(BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql)
    add_executable(phonebook-gui
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/ContactDialog.cpp
        src/storage/PostgresContactRepository.cpp
    )
    target_link_libraries(phonebook-gui PRIVATE phonebook_core Qt6::Widgets Qt6::Sql)
endif()
