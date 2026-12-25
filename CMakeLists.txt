cmake_minimum_required(VERSION 3.22)
project(asuka LANGUAGES CXX)

set(ASUKA_VERSION "dev" CACHE STRING "The version asuka reports")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)
find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent LinguistTools Multimedia Quick QuickControls2)
find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc)
qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
