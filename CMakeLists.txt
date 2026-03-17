cmake_minimum_required(VERSION 3.14)
project(RealEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Silence FetchContent progress spam
set(FETCHCONTENT_QUIET ON)

add_subdirectory(engine)
add_subdirectory(editor)
add_subdirectory(game)
