# Android NDK r27 toolchain wrapper for freac-android (arm64-v8a, minSdk 26, 16 KB page aligned)
# Pass -DFREAC_ANDROID_NDK=/path/to/ndk or set ANDROID_NDK_HOME if not using NDK's own toolchain directly.

if(DEFINED ENV{ANDROID_NDK_HOME} AND NOT DEFINED ANDROID_NDK)
    set(ANDROID_NDK "$ENV{ANDROID_NDK_HOME}")
elseif(NOT DEFINED ANDROID_NDK)
    set(ANDROID_NDK "C:/Users/mocri/Downloads/App/android-ndk-r27")
endif()

set(ANDROID_ABI "arm64-v8a" CACHE STRING "" FORCE)
set(ANDROID_PLATFORM "android-26" CACHE STRING "" FORCE)
set(ANDROID_STL "c++_static" CACHE STRING "" FORCE)
set(ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES ON CACHE BOOL "" FORCE)

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
