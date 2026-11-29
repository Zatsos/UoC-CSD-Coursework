cmake_minimum_required(VERSION 3.27)
project(simotren C)

set(CMAKE_C_STANDARD 11)

include_directories(.)

add_executable(simotren
        main.c
        Movie.c
        Movie.h)
