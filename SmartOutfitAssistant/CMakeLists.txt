cmake_minimum_required(VERSION 3.20)

project(SmartOutfitAssistant LANGUAGES CXX)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_library(outfit_core
    src/utils.cpp
    src/file_io.cpp
)
target_include_directories(outfit_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(outfit_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(outfit_core PRIVATE /W4 /utf-8)
endif()

option(BUILD_EASYX_GUI "Build the EasyX graphical application" ON)
set(EASYX_ROOT "" CACHE PATH "EasyX installation directory")

if(BUILD_EASYX_GUI AND WIN32)
    set(EASYX_VS_ROOT "${CMAKE_GENERATOR_INSTANCE}/VC/Auxiliary/VS")
    find_path(EASYX_INCLUDE_DIR graphics.h
        HINTS
            "${EASYX_ROOT}/include"
            "${EASYX_ROOT}"
            "${EASYX_VS_ROOT}/include")
    find_library(EASYX_LIBRARY
        NAMES EasyXw easyx
        HINTS
            "${EASYX_ROOT}/lib/x64"
            "${EASYX_ROOT}/lib"
            "${EASYX_ROOT}"
            "${EASYX_VS_ROOT}/lib/x64")

    if(EASYX_INCLUDE_DIR AND EASYX_LIBRARY)
        add_executable(SmartOutfitAssistant WIN32
            src/main_graphics.cpp
            src/graphics_core.cpp
            src/ui_widgets.cpp
            src/matting.cpp
            src/scoring.cpp
            src/screens.cpp
        )
        target_include_directories(SmartOutfitAssistant PRIVATE "${EASYX_INCLUDE_DIR}")
        target_link_libraries(SmartOutfitAssistant PRIVATE outfit_core "${EASYX_LIBRARY}" comdlg32)
        target_compile_definitions(SmartOutfitAssistant PRIVATE UNICODE _UNICODE)
        if(MSVC)
            target_compile_options(SmartOutfitAssistant PRIVATE /W4 /utf-8)
        endif()
    else()
        message(STATUS "EasyX was not found; building the core library and tests only.")
    endif()
endif()

include(CTest)
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/wear_core_tests.cpp")
    add_executable(outfit_core_tests tests/wear_core_tests.cpp)
    target_link_libraries(outfit_core_tests PRIVATE outfit_core)
    if(MSVC)
        target_compile_options(outfit_core_tests PRIVATE /W4 /utf-8)
    endif()
    add_test(NAME outfit_core_tests COMMAND outfit_core_tests)
endif()
