cmake_minimum_required(VERSION 3.16)
project(lame C)

file(GLOB LAME_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/libmp3lame/*.c")
list(FILTER LAME_SOURCES EXCLUDE REGEX ".*(depdgopt|portableio)\\.c$")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/config.h" [=[
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MATH_H 1
#define HAVE_MEMCPY 1
#define STDC_HEADERS 1
#define TIME_WITH_SYS_TIME 1
#define SIZEOF_SHORT 2
#define SIZEOF_INT 4
#define SIZEOF_LONG 8
#define SIZEOF_LONG_LONG 8
#define SIZEOF_FLOAT 4
#define SIZEOF_DOUBLE 8
#define HAVE_IEEE754_FLOAT32_T 1
typedef float ieee754_float32_t;
typedef double ieee754_float64_t;
#define TAKEHIRO_IEEE754_HACK 1
#define USE_FAST_LOG 1
#define HAVE_MPGLIB 1
#define DECODE_ON_THE_FLY 1
]=])

file(GLOB MPG_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mpglib/*.c")

add_library(mp3lame SHARED ${LAME_SOURCES} ${MPG_SOURCES})
target_include_directories(mp3lame PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libmp3lame"
    "${CMAKE_CURRENT_SOURCE_DIR}/mpglib"
)
target_compile_definitions(mp3lame PRIVATE HAVE_CONFIG_H=1)
target_link_libraries(mp3lame PRIVATE m)
install(TARGETS mp3lame LIBRARY DESTINATION lib)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/lame.h" DESTINATION include/lame)
