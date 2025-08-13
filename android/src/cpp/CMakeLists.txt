cmake_minimum_required(VERSION 3.10)
project(srt_bridge)

add_library(srt_bridge SHARED srt_receiver.cpp)
find_library(log-lib log)
add_library(srt SHARED IMPORTED)
set_target_properties(srt PROPERTIES IMPORTED_LOCATION
    ${CMAKE_CURRENT_SOURCE_DIR}/../jniLibs/arm64-v8a/libsrt.so)

target_include_directories(srt_bridge PRIVATE .)
target_link_libraries(srt_bridge srt ${log-lib})