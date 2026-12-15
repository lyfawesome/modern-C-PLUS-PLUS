cmake_minimum_required(VERSION 3.20)
project(sum_demo LANGUAGES CXX)

add_subdirectory(math)
add_executable(show_sum main.cpp)
target_link_libraries(show_sum PRIVATE book_math)

enable_testing()
add_test(NAME sum123 COMMAND show_sum)
