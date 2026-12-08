cmake_minimum_required(VERSION 3.14)
project(laberinto_pilas LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Logica compartida entre el programa y las pruebas.
add_library(laberinto_core src/laberinto.cpp src/solucionador.cpp)
target_include_directories(laberinto_core PUBLIC include)

add_executable(laberinto src/main.cpp src/consola.cpp)
target_link_libraries(laberinto PRIVATE laberinto_core)

add_executable(pruebas tests/pruebas.cpp)
target_link_libraries(pruebas PRIVATE laberinto_core)

# Copia los laberintos junto al ejecutable para poder correrlo desde build/.
file(COPY mazes DESTINATION ${CMAKE_BINARY_DIR})

enable_testing()
add_test(NAME pruebas COMMAND pruebas)
add_test(NAME resuelve_original
         COMMAND laberinto mazes/maze.txt --entrada 1 1 --sin-animacion --sin-color
         WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME detecta_atrapado
         COMMAND laberinto mazes/atrapado.txt --entrada 1 1 --sin-animacion --sin-color
         WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(detecta_atrapado PROPERTIES WILL_FAIL TRUE)
