cmake_minimum_required(VERSION 3.18)
project(ffmod)

add_library(ffmod SHARED native-lib.cpp)

find_library(log-lib log)
target_link_libraries(ffmod ${log-lib})
