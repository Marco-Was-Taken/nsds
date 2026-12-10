cmake_minimum_required(VERSION 3.16)
project(nsds_mpi C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(MPI REQUIRED COMPONENTS C)

# Helper to register a standalone MPI C executable
function(add_mpi_target target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE MPI::MPI_C m)
    target_compile_options(${target_name} PRIVATE -Wall -O2)
endfunction()

# Lab 1 exercises
file(GLOB LAB1_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/lab/lab1/src/*.c")
foreach(src ${LAB1_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_mpi_target("lab1_${name}" ${src})
endforeach()

# Reusable lecture templates
file(GLOB TEMPLATE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mpi-lab-template/src/*.c")
foreach(src ${TEMPLATE_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_mpi_target("tpl_${name}" ${src})
endforeach()

# Practice files
file(GLOB PRACTICE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mpi-practice/*.c")
foreach(src ${PRACTICE_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_mpi_target("practice_${name}" ${src})
endforeach()

# Exam files
file(GLOB EXAM_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mpi-exam/*.c")
foreach(src ${EXAM_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_mpi_target("exam_${name}" ${src})
endforeach()
