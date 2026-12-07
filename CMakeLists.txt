cmake_minimum_required(VERSION 3.18)

project(PROJETO_FINAL_DCC136 VERSION 1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Tipo de build" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Build dentro da raiz não é permitido. Use: cmake -S . -B build")
endif()


set(SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AG.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DE.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/FOeval.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/tests.cpp
)

file(GLOB HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp
)

if(NOT SOURCES)
    message(FATAL_ERROR "Nenhum arquivo .cpp encontrado em src/")
endif()

add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

find_package(Threads REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE Threads::Threads)

option(USE_OPENCL_FOEVAL "Usar OpenCL para acelerar a função objetivo" OFF)
option(USE_CUDA_FOEVAL "Usar CUDA para acelerar a função objetivo" OFF)

if(USE_OPENCL_FOEVAL AND USE_CUDA_FOEVAL)
    message(FATAL_ERROR "Ative apenas uma das opções: USE_OPENCL_FOEVAL ou USE_CUDA_FOEVAL")
endif()

if(USE_OPENCL_FOEVAL)
    find_package(OpenCL REQUIRED)

    target_sources(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/FOevalOpenCL.cpp
    )

    target_compile_definitions(${PROJECT_NAME} PRIVATE
        USE_OPENCL_FOEVAL
    )

    target_link_libraries(${PROJECT_NAME} PRIVATE
        OpenCL::OpenCL
    )
endif()

if(USE_CUDA_FOEVAL)
    if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
        set(CMAKE_CUDA_ARCHITECTURES native)
    endif()

    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)

    target_sources(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/FOevalGPU.cu
    )

    target_compile_definitions(${PROJECT_NAME} PRIVATE
        USE_CUDA_FOEVAL
    )

    target_link_libraries(${PROJECT_NAME} PRIVATE
        CUDA::cudart
    )
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        /permissive-
    )
else()
  target_compile_options(${PROJECT_NAME} PRIVATE
         -Wall
         -Wextra
         -Wpedantic
         -Wshadow
         -Wconversion
     )
  
     target_compile_options(${PROJECT_NAME} PRIVATE
         $<$<CONFIG:Debug>:-g>
         $<$<CONFIG:Debug>:-O0>
         $<$<CONFIG:Debug>:-fsanitize=address,undefined>
     )
  
     target_link_options(${PROJECT_NAME} PRIVATE
         $<$<CONFIG:Debug>:-fsanitize=address,undefined>
     )
endif()