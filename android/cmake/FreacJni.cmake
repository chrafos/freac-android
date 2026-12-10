# JNI shared library target (libfreac_jni.so) for Android arm64-v8a
# Links freac_core, boca, smooth_core, and built-in static BoCA components (including AAudio).

set(FREAC_JNI_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/android/jni/freac_jni_bridge.cpp
)

set(FREAC_JNI_LINK_INPUTS
    ${FREAC_JNI_SOURCES}
)

if(FREAC_ANDROID_STATIC_BUILTIN_COMPONENTS AND TARGET freac_components_builtin)
    list(APPEND FREAC_JNI_LINK_INPUTS $<TARGET_OBJECTS:freac_components_builtin>)
endif()

add_library(freac_jni SHARED ${FREAC_JNI_LINK_INPUTS})

set_target_properties(freac_jni PROPERTIES
    OUTPUT_NAME "freac_jni"
)

target_include_directories(freac_jni
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/android/jni
        ${CMAKE_CURRENT_SOURCE_DIR}/android/core
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(freac_jni
    PRIVATE
        freac_core
        boca
        smooth_core
        log
        android
)

if(FREAC_ANDROID_STATIC_BUILTIN_COMPONENTS AND TARGET freac_components_builtin)
    target_link_libraries(freac_jni PRIVATE
        boca_headless_config
        boca_alac_codec
        boca_hdcd_codec
        boca_freesurround_codec
        boca_id3lib
        boca_xspf_deps
        aaudio
    )
endif()

# Ensure JNI_OnLoad & Java_org_freac_android_core_NativeBridge_* symbols remain exported
# even when compiled with -fvisibility=hidden.
# (JNIEXPORT already expands to __attribute__((visibility("default"))).)
freac_apply_size_flags(freac_jni)
