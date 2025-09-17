cmake_minimum_required(VERSION 3.22)
project(546821 C)

set(CMAKE_C_STANDARD 11)

add_executable(546821 main.c
                config.h
                config.c
                logger.c 
                logger.h
                )
