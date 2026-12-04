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
