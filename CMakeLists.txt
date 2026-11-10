cmake_minimum_required(VERSION 3.25)
project(terere C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


add_executable(terere src/main.c src/pe_loader.c src/file.c src/windows.c)
target_compile_options(terere PRIVATE -Werror -Wall -Wextra -Wconversion -Wshadow)
