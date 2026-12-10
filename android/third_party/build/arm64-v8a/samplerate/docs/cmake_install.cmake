# Install script for directory: C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/prebuilt/arm64-v8a")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "0")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "TRUE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "C:/Users/mocri/Downloads/App/android-ndk-r27/toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-objdump.exe")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/doc/libsamplerate" TYPE FILE FILES
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/api.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/api_callback.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/api_full.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/api_misc.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/api_simple.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/bugs.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/download.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/faq.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/history.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/index.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/license.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/lists.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/quality.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/win32.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/samplerate/docs/SRC.png"
    )
endif()

