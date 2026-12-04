cmake_minimum_required(VERSION 3.25)
project(trip_price LANGUAGES CXX)

add_subdirectory(library)
add_executable(trip_price main.cpp)
target_link_libraries(trip_price PRIVATE trip_fare)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME launches COMMAND trip_price)
endif()
