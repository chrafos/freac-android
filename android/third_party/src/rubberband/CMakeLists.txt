cmake_minimum_required(VERSION 3.16)
project(rubberband C CXX)
set(CMAKE_CXX_STANDARD 17)

add_library(rubberband SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/single/RubberBandSingle.cpp"
)
target_include_directories(rubberband PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/rubberband"
)
target_compile_definitions(rubberband PRIVATE
    NO_THREAD_CHECKS=1
    NO_TIMING=1
    USE_BUILTIN_FFT=1
    USE_BQRESAMPLER=1
)
target_link_libraries(rubberband PRIVATE m)
install(TARGETS rubberband LIBRARY DESTINATION lib)
