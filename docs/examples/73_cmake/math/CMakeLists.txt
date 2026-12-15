add_library(book_math STATIC sum.cpp)
target_include_directories(book_math PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(book_math PUBLIC cxx_std_20)
