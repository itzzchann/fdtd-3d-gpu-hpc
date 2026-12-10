cmake_minimum_required(VERSION 3.16)
project(fdtd_hpc LANGUAGES CXX)

option(FDTD_ENABLE_OPENMP "Build OpenMP backend support" ON)
option(FDTD_ENABLE_CUDA "Build CUDA backend when nvcc is available" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Visual Studio đặt exe vào build/Release; gom hết về build/ để lệnh chạy giống Linux.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER ${cfg} CFG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG} ${CMAKE_BINARY_DIR})
endforeach()

# OpenMP mặc định của MSVC là bản 2.0, không có collapse(2): dùng runtime LLVM (VS 2019 16.9 trở lên).
function(fdtd_use_openmp target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /openmp:llvm)
        target_compile_definitions(${target} PRIVATE FDTD_HAS_OPENMP=1)
    elseif(OpenMP_CXX_FOUND)
        target_link_libraries(${target} PRIVATE OpenMP::OpenMP_CXX)
        target_compile_definitions(${target} PRIVATE FDTD_HAS_OPENMP=1)
    endif()
endfunction()
if(FDTD_ENABLE_OPENMP AND NOT MSVC)
    find_package(OpenMP QUIET)
    if(NOT OpenMP_CXX_FOUND)
        message(STATUS "OpenMP not found; building CPU target without OpenMP")
    endif()
endif()
set(FDTD_OPENMP_ON OFF)
if(FDTD_ENABLE_OPENMP AND (MSVC OR OpenMP_CXX_FOUND))
    set(FDTD_OPENMP_ON ON)
endif()

add_executable(fdtd_cpu
    src/config.cpp
    src/physics.cpp
    src/reference.cpp
    src/openmp.cpp
    src/main.cpp
)
target_include_directories(fdtd_cpu PRIVATE include)
if(MSVC)
    target_compile_options(fdtd_cpu PRIVATE /W4)
else()
    target_compile_options(fdtd_cpu PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(FDTD_OPENMP_ON)
    fdtd_use_openmp(fdtd_cpu)
endif()

enable_testing()
if(NOT WIN32)  # bài test này viết bằng bash
    add_test(NAME smoke_cli
        COMMAND bash ${CMAKE_SOURCE_DIR}/tests/smoke_cli.sh
                $<TARGET_FILE:fdtd_cpu>
                ${CMAKE_BINARY_DIR}/smoke.json)
    set_tests_properties(smoke_cli PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()
add_executable(test_physics tests/test_physics.cpp src/physics.cpp)
add_executable(test_config tests/test_config.cpp src/physics.cpp src/config.cpp)
add_executable(test_reference tests/test_reference.cpp src/physics.cpp src/reference.cpp)
add_executable(test_scenarios tests/test_scenarios.cpp src/physics.cpp src/reference.cpp)
add_executable(test_cfl_validation tests/test_cfl_validation.cpp src/physics.cpp)
add_executable(test_boundary tests/test_boundary.cpp src/physics.cpp src/reference.cpp)
foreach(test_target test_physics test_config test_reference test_scenarios test_cfl_validation test_boundary)
    target_include_directories(${test_target} PRIVATE include)
    # Tests rely on assert(), so keep it active in Release builds.
    if(MSVC)
        target_compile_options(${test_target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${test_target} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ${test_target} COMMAND ${test_target})
endforeach()
add_executable(test_openmp tests/test_openmp.cpp src/physics.cpp src/reference.cpp src/openmp.cpp)
target_include_directories(test_openmp PRIVATE include)
if(MSVC)
    target_compile_options(test_openmp PRIVATE /UNDEBUG)
else()
    target_compile_options(test_openmp PRIVATE -UNDEBUG)
endif()
if(FDTD_OPENMP_ON)
    fdtd_use_openmp(test_openmp)
    add_test(NAME test_openmp COMMAND test_openmp)
endif()

# Chương trình kiểm chứng vật lý cho bench/physics_report.py
add_executable(physics_check bench/physics_check.cpp src/reference.cpp src/physics.cpp src/config.cpp)
target_include_directories(physics_check PRIVATE include)

if(FDTD_ENABLE_CUDA)
    include(CheckLanguage)
    check_language(CUDA)
    if(CMAKE_CUDA_COMPILER)
        enable_language(CUDA)
        add_executable(fdtd_cuda cuda/cuda_main.cu cuda/fdtd_basic.cu cuda/fdtd_optimized.cu src/config.cpp src/physics.cpp src/reference.cpp)
        set_target_properties(fdtd_cuda PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED ON)
        target_include_directories(fdtd_cuda PRIVATE include)
    else()
        message(STATUS "CUDA compiler not found; skipping fdtd_cuda")
    endif()
endif()