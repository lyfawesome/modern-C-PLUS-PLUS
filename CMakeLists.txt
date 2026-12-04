cmake_minimum_required(VERSION 3.25)
project(modern_cpp_book LANGUAGES C CXX)

include(CTest)

option(CPP_BOOK_CXX23 "Build the C++23 examples" ON)
option(CPP_BOOK_MODULES "Build the C++20 named-module example (CMake 3.28+)" OFF)
option(CPP_BOOK_CUDA "Build and test the CUDA example (needs a CUDA device)" OFF)
option(CPP_BOOK_REFLECTION "Build the GCC 16 experimental reflection example" OFF)

if(CPP_BOOK_CUDA)
    enable_language(CUDA)
endif()

function(add_example name standard)
    if(standard STREQUAL "23" AND NOT CPP_BOOK_CXX23)
        return()
    endif()

    set(case_dir "${PROJECT_SOURCE_DIR}/docs/examples/${name}")
    add_executable(${name} "${case_dir}/main.cpp" ${ARGN})
    set_target_properties(${name} PROPERTIES
        CXX_STANDARD "${standard}"
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin"
    )

    if(MSVC)
        target_compile_options(${name} PRIVATE
            "$<$<COMPILE_LANGUAGE:CXX>:/W4;/utf-8>"
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${name} PRIVATE
            "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>"
        )
    endif()

    if(BUILD_TESTING)
        add_test(NAME ${name}
            COMMAND "${CMAKE_COMMAND}"
                "-DPROGRAM=$<TARGET_FILE:${name}>"
                "-DEXPECTED=${case_dir}/stdout.txt"
                -P "${PROJECT_SOURCE_DIR}/cmake/check_output.cmake"
        )
        set_tests_properties(${name} PROPERTIES TIMEOUT 60 WORKING_DIRECTORY "${case_dir}")
    endif()
endfunction()

add_subdirectory(docs/examples)
