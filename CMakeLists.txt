cmake_minimum_required(VERSION 3.16)
project(constfold_ir CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fold fold.cpp)
target_include_directories(fold PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(fold PRIVATE -Wall -Wextra)

add_executable(constfold main.cpp)
target_link_libraries(constfold PRIVATE fold)

enable_testing()
add_executable(fold_tests test_fold.cpp)
target_link_libraries(fold_tests PRIVATE fold)
add_test(NAME fold_tests COMMAND fold_tests)
