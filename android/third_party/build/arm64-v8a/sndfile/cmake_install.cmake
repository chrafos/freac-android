# Install script for directory: C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile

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
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so" AND
     NOT IS_SYMLINK "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so")
    file(RPATH_CHECK
         FILE "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so"
         RPATH "")
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE SHARED_LIBRARY FILES "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/build/arm64-v8a/sndfile/libsndfile.so")
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so" AND
     NOT IS_SYMLINK "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so")
    if(CMAKE_INSTALL_DO_STRIP)
      execute_process(COMMAND "C:/Users/mocri/Downloads/App/android-ndk-r27/toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-strip.exe" "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libsndfile.so")
    endif()
  endif()
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE FILE FILES
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/include/sndfile.h"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/include/sndfile.hh"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/doc/libsndfile" TYPE FILE FILES
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/index.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/libsndfile.jpg"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/libsndfile.css"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/print.css"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/api.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/command.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/bugs.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/formats.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/sndfile_info.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/new_file_type_howto.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/win32.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/FAQ.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/lists.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/embedded_files.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/octave.md"
    "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/src/sndfile/docs/tutorial.md"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/build/arm64-v8a/sndfile/sndfile.pc")
endif()

if(CMAKE_INSTALL_COMPONENT)
  set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
file(WRITE "C:/Users/mocri/Downloads/Project/freac-android/android/third_party/build/arm64-v8a/sndfile/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
