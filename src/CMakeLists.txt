cmake_minimum_required(VERSION 3.16)
project(LibraryManagementSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Default to Release (fast) when nobody picks a build type.
# Always use Release for timing experiments, Debug can be way slower.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Tells the code where the data folder is, so it works from any build folder
# on both Windows and Mac.
set(DATA_DIR "${CMAKE_SOURCE_DIR}/data")

# Program 1: turns data/books_1M.json (from Kaggle) into data/library_1M.csv
add_executable(generate_dataset src/GenerateDataset.cpp src/Book.h src/Dataset.h)
target_compile_definitions(generate_dataset PRIVATE DATA_DIR="${DATA_DIR}")

# Program 2: the command line library menu
# (the .h files are listed so they show up in Qt Creator's project tree)
add_executable(library src/main.cpp src/Book.h src/Dataset.h src/User.h
               src/Search.h src/Sort.h src/Timer.h src/Experiment.h)
target_compile_definitions(library PRIVATE DATA_DIR="${DATA_DIR}")

# Program 3: the window version (Qt Widgets), using the same search and sort code.
# It only gets built if Qt is installed, so programs 1 and 2 build anywhere.
find_package(Qt6 QUIET COMPONENTS Widgets)
if(Qt6_FOUND)
    add_executable(library_gui src/LibraryWindow.cpp src/Book.h src/Dataset.h src/User.h
                   src/Search.h src/Sort.h src/Timer.h src/Experiment.h)
    target_compile_definitions(library_gui PRIVATE DATA_DIR="${DATA_DIR}")
    target_link_libraries(library_gui PRIVATE Qt6::Widgets)
endif()
