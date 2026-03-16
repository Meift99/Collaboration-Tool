cmake_minimum_required(VERSION 3.16)
project(CollaborationTool LANGUAGES CXX)

# Global C++ and Qt build settings.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Prefer Qt6, fall back to Qt5.
find_package(Qt6 COMPONENTS Widgets Network Sql QUIET)
if(Qt6_FOUND)
  set(QT_VERSION 6)
else()
  find_package(Qt5 COMPONENTS Widgets Network Sql REQUIRED)
  set(QT_VERSION 5)
endif()

# Shared include root for subprojects.
set(PROJECT_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Apply common warnings.
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Modular subprojects.
add_subdirectory(src)
add_subdirectory(apps)
