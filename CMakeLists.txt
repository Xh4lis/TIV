cmake_minimum_required(VERSION 3.14)
project(Projet_OpenCV_CMake)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)

include_directories(include ${OpenCV_INCLUDE_DIRS})

add_executable(Projet_OpenCV_CMake
        include/histogram.hpp
        include/rotation.hpp
        include/grille.hpp
        include/trace.hpp
        include/roi.hpp
        src/histogram.cpp
        src/grille.cpp
        src/trace.cpp
        src/roi.cpp
        src/main_test_opencv.cpp
)

target_link_libraries(Projet_OpenCV_CMake ${OpenCV_LIBS})

# Exec temporaire
add_executable(rotation src/rotation.cpp)
target_link_libraries(rotation ${OpenCV_LIBS})
