cmake_minimum_required(VERSION 4.4)
project(TeacupEngine)

set(CMAKE_CXX_STANDARD 20)

add_executable(TeacupEngine main.cpp
        UI/TeaUI.cpp
        UI/TeaUI.h)
