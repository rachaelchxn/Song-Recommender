cmake_minimum_required(VERSION 3.26)
project(songs C)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_STANDARD 11)

add_executable(songs main.c ReadData.c Songs.c Users.c)
