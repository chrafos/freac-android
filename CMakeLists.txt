cmake_minimum_required(VERSION 3.22.1)

project(freac_android LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/android/cmake")

include(OptimizationFlags)
freac_configure_android_abi_flags()

# Phase 1: Headless smooth_core foundation + fd:// stream driver
include(SmoothCore)

# Phase 2: BoCA runtime + GUI-decoupled freac_core engine
include(BocaCore)
include(FreacCore)

# Phase 3: Built-in BoCA components, AAudio output, codec wrappers & optional pack targets
include(BocaComponents)

# Phase 4+: JNI bridge, third-party codec builds, and Jetpack Compose app will be included below.
