set(PROJECT_NAME assignment1)
set(SOURCE_FILES
  main.c
)

cmake_minimum_required(VERSION 3.10)
project(${PROJECT_NAME})


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-fdiagnostics-color=always)

find_package(MPI REQUIRED)
add_executable(${PROJECT_NAME} ${SOURCE_FILES})

target_link_libraries(${PROJECT_NAME} PRIVATE 
  m
  MPI::MPI_C
)
# set_target_properties(hello_mpi PROPERTIES C_STANDARD 11)


