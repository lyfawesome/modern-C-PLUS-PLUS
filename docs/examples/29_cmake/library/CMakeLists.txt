add_library(trip_fare STATIC fare.cpp)
target_include_directories(trip_fare PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(trip_fare PUBLIC cxx_std_20)
