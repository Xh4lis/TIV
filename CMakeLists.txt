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
        include/page_code.hpp
        include/detect_imagettes.hpp
        include/match_modeles.hpp
        include/train_test.hpp
        src/histogram.cpp
        src/grille.cpp
        src/detect_imagettes.cpp
        src/match_modeles.cpp
        src/trace.cpp
        src/train_test.cpp
        src/roi.cpp
        src/rotation.cpp
        src/page_code.cpp
        src/main_test_opencv.cpp
)

target_link_libraries(Projet_OpenCV_CMake ${OpenCV_LIBS})

