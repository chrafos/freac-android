# Third-Party Codec Builds for fre:ac Android (arm64-v8a)
#
# Modes:
# 1. Prebuilt / Staged External Codec Libraries (`FREAC_THIRD_PARTY_PREFIX` or
#    `android/third_party/prebuilt/arm64-v8a`):
#    Imports existing `lib*.so` / `lib*.a` built by `build_codecs_arm64.sh` or CI.
# 2. CMake FetchContent / Source Subdir (`FREAC_THIRD_PARTY_BUILD_FROM_SOURCE=ON`):
#    Builds core codecs directly inside Gradle's CMake configure/build using NDK r27
#    (`-O3 -march=armv8-a+simd`, `-Wl,-z,max-page-size=16384`, `BUILD_SHARED_LIBS=ON`)
#    from pinned tarballs/git tags or local `android/third_party/src/<lib>` mirrors.
#
# Expected runtime shared library names loaded by BoCA::Utilities::LoadCodecDLL():
# - Base APK (`nativeLibraryDir`):
#     libogg.so, libFLAC.so, libmp3lame.so, libmpg123.so, libvorbis.so, libvorbisenc.so,
#     libopus.so, libfdk-aac.so, libmp4v2.so, libsamplerate.so, libsndfile.so, librubberband.so
# - Optional Module Packs (`appData/boca/codecs/`):
#     ai-denoise:   librnnoise.so
#     extra-codecs: libbonk.so, libMAC.so, libspeex.so
#     cd-ripper:    libcdio.so, libcdio_cdda.so, libcdio_paranoia.so, libcdda_interface.so, libcdda_paranoia.so

set(FREAC_THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android/third_party")
set(FREAC_THIRD_PARTY_PREFIX "${FREAC_THIRD_PARTY_DIR}/prebuilt/${ANDROID_ABI}" CACHE PATH
    "Install prefix containing lib/ and include/ for prebuilt arm64-v8a codec libraries")
set(FREAC_THIRD_PARTY_SRC_DIR "${FREAC_THIRD_PARTY_DIR}/src" CACHE PATH
    "Optional local mirror directory of extracted third-party codec sources")

option(FREAC_THIRD_PARTY_BUILD_FROM_SOURCE "Build CMake-native third-party codecs from source during CMake configure" OFF)
option(FREAC_THIRD_PARTY_STAGE_TO_JNI_DIR "Copy staged codec .so files into Gradle jniLibs output when present" ON)

set(FREAC_CODEC_STAGE_DIR "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}" CACHE PATH
    "Output directory where staged codec .so files are placed alongside libfreac_jni.so")

# Canonical list of core runtime codec libraries needed by base APK wrappers
set(FREAC_BASE_CODEC_LIBS
    ogg
    FLAC
    mp3lame
    mpg123
    vorbis
    vorbisenc
    opus
    fdk-aac
    mp4v2
    samplerate
    sndfile
    rubberband
)

set(FREAC_OPTIONAL_PACK_CODEC_LIBS
    rnnoise
    bonk
    MAC
    speex
)

# Register IMPORTED targets + optional staging rules for prebuilt codec .so files
set(FREAC_STAGED_CODEC_TARGETS "")

function(freac_register_prebuilt_codec lib_name)
    set(_so_path "${FREAC_THIRD_PARTY_PREFIX}/lib/lib${lib_name}.so")
    if(EXISTS "${_so_path}")
        set(_tgt "thirdparty_${lib_name}")
        if(NOT TARGET "${_tgt}")
            add_library(${_tgt} SHARED IMPORTED GLOBAL)
            set_target_properties(${_tgt} PROPERTIES
                IMPORTED_LOCATION "${_so_path}"
            )
            if(EXISTS "${FREAC_THIRD_PARTY_PREFIX}/include")
                set_target_properties(${_tgt} PROPERTIES
                    INTERFACE_INCLUDE_DIRECTORIES "${FREAC_THIRD_PARTY_PREFIX}/include"
                )
            endif()
        endif()

        if(FREAC_THIRD_PARTY_STAGE_TO_JNI_DIR AND FREAC_CODEC_STAGE_DIR)
            add_custom_target(stage_codec_${lib_name} ALL
                COMMAND ${CMAKE_COMMAND} -E make_directory "${FREAC_CODEC_STAGE_DIR}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_so_path}" "${FREAC_CODEC_STAGE_DIR}/lib${lib_name}.so"
                COMMENT "Staging lib${lib_name}.so (${ANDROID_ABI})"
            )
            list(APPEND FREAC_STAGED_CODEC_TARGETS stage_codec_${lib_name})
            set(FREAC_STAGED_CODEC_TARGETS "${FREAC_STAGED_CODEC_TARGETS}" PARENT_SCOPE)
        endif()
    endif()
endfunction()

foreach(_lib IN LISTS FREAC_BASE_CODEC_LIBS)
    freac_register_prebuilt_codec(${_lib})
endforeach()

# ---------------------------------------------------------------------------
# Optional FetchContent / local-mirror CMake source builds for core codecs
# Uses NDK r27 arm64-v8a with NEON (-O3 -march=armv8-a+simd) & 16 KB alignment
# ---------------------------------------------------------------------------
if(FREAC_THIRD_PARTY_BUILD_FROM_SOURCE)
    include(FetchContent)

    set(_save_shared ${BUILD_SHARED_LIBS})
    set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)

    # Apply global C/CXX flags for all CMake-built codec subprojects
    set(_codec_c_flags "-O3 -march=armv8-a+simd -fPIC -D_FILE_OFFSET_BITS=64")
    set(_codec_cxx_flags "-O3 -march=armv8-a+simd -fPIC -D_FILE_OFFSET_BITS=64")
    set(_codec_ld_flags "-Wl,-z,max-page-size=16384 -Wl,--gc-sections")

    # Helper macro prefers local mirror at android/third_party/src/<name> if extracted
    macro(freac_declare_codec name url_or_repo tag)
        if(EXISTS "${FREAC_THIRD_PARTY_SRC_DIR}/${name}/CMakeLists.txt")
            FetchContent_Declare(${name}
                SOURCE_DIR "${FREAC_THIRD_PARTY_SRC_DIR}/${name}"
            )
        else()
            FetchContent_Declare(${name}
                GIT_REPOSITORY "${url_or_repo}"
                GIT_TAG        "${tag}"
                GIT_SHALLOW    TRUE
            )
        endif()
    endmacro()

    # 1) libogg (1.3.5)
    if(NOT TARGET ogg)
        set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(INSTALL_DOCS OFF CACHE BOOL "" FORCE)
        set(INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "" FORCE)
        set(INSTALL_CMAKE_PACKAGE_MODULE OFF CACHE BOOL "" FORCE)
        freac_declare_codec(ogg "https://github.com/xiph/ogg.git" "v1.3.5")
        FetchContent_MakeAvailable(ogg)
        target_compile_options(ogg PRIVATE -O3 -march=armv8-a+simd)
        target_link_options(ogg PRIVATE -Wl,-z,max-page-size=16384)
        set_target_properties(ogg PROPERTIES OUTPUT_NAME "ogg")
    endif()

    # 2) libvorbis + libvorbisenc (1.3.7)
    if(NOT TARGET vorbis)
        freac_declare_codec(vorbis "https://github.com/xiph/vorbis.git" "v1.3.7")
        FetchContent_MakeAvailable(vorbis)
        foreach(_vt IN ITEMS vorbis vorbisenc vorbisfile)
            if(TARGET ${_vt})
                target_compile_options(${_vt} PRIVATE -O3 -march=armv8-a+simd)
                target_link_options(${_vt} PRIVATE -Wl,-z,max-page-size=16384)
            endif()
        endforeach()
    endif()

    # 3) libFLAC (1.4.3 / 1.5.0 - ARM64 CRC/NEON enabled)
    if(NOT TARGET FLAC)
        set(BUILD_CXXLIBS OFF CACHE BOOL "" FORCE)
        set(BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BUILD_UTILS OFF CACHE BOOL "" FORCE)
        set(WITH_OGG ON CACHE BOOL "" FORCE)
        set(ENABLE_MULTITHREADING ON CACHE BOOL "" FORCE)
        freac_declare_codec(flac "https://github.com/xiph/flac.git" "1.4.3")
        FetchContent_MakeAvailable(flac)
        if(TARGET FLAC)
            target_compile_options(FLAC PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(FLAC PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 4) libopus (1.5.2 - ARM64 NEON intrinsics & dotprod)
    if(NOT TARGET opus)
        set(OPUS_BUILD_SHARED_LIBRARY ON CACHE BOOL "" FORCE)
        set(OPUS_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
        set(OPUS_BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(OPUS_DISABLE_INTRINSICS OFF CACHE BOOL "" FORCE)
        freac_declare_codec(opus "https://github.com/xiph/opus.git" "v1.5.2")
        FetchContent_MakeAvailable(opus)
        if(TARGET opus)
            target_compile_options(opus PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(opus PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 5) fdk-aac (v2.0.3 - ARM64 NEON)
    if(NOT TARGET fdk-aac)
        set(BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
        freac_declare_codec(fdk-aac "https://github.com/mstorsjo/fdk-aac.git" "v2.0.3")
        FetchContent_MakeAvailable(fdk-aac)
        if(TARGET fdk-aac)
            target_compile_options(fdk-aac PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(fdk-aac PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 6) libsamplerate (0.2.2)
    if(NOT TARGET samplerate)
        set(LIBSAMPLERATE_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(LIBSAMPLERATE_INSTALL OFF CACHE BOOL "" FORCE)
        freac_declare_codec(libsamplerate "https://github.com/libsndfile/libsamplerate.git" "0.2.2")
        FetchContent_MakeAvailable(libsamplerate)
        if(TARGET samplerate)
            target_compile_options(samplerate PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(samplerate PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 7) libsndfile (1.2.2 - external ogg/vorbis/flac/opus already available)
    if(NOT TARGET sndfile)
        set(BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BUILD_REGTEST OFF CACHE BOOL "" FORCE)
        set(ENABLE_PACKAGE_CONFIG OFF CACHE BOOL "" FORCE)
        freac_declare_codec(libsndfile "https://github.com/libsndfile/libsndfile.git" "1.2.2")
        FetchContent_MakeAvailable(libsndfile)
        if(TARGET sndfile)
            target_compile_options(sndfile PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(sndfile PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 8) mpg123 (1.32.x - ports/cmake subdir with NEON64 assembly)
    if(EXISTS "${FREAC_THIRD_PARTY_SRC_DIR}/mpg123/ports/cmake/CMakeLists.txt")
        set(BUILD_LIBOUT123 OFF CACHE BOOL "" FORCE)
        set(NO_MOREINFO OFF CACHE BOOL "" FORCE)
        add_subdirectory("${FREAC_THIRD_PARTY_SRC_DIR}/mpg123/ports/cmake" "${CMAKE_BINARY_DIR}/_thirdparty_mpg123")
        if(TARGET libmpg123)
            set_target_properties(libmpg123 PROPERTIES OUTPUT_NAME "mpg123")
            target_compile_options(libmpg123 PRIVATE -O3 -march=armv8-a+simd)
            target_link_options(libmpg123 PRIVATE -Wl,-z,max-page-size=16384)
        endif()
    endif()

    # 9) LAME, mp4v2, rubberband, rnnoise, bonk, MAC, speex:
    #    Use android/third_party/build_codecs_arm64.sh (autotools/meson/Makefiles -> prebuilt/arm64-v8a)
    #    or extract into android/third_party/src/<name> with a CMakeLists.txt wrapper.

    set(BUILD_SHARED_LIBS ${_save_shared} CACHE BOOL "" FORCE)
endif()
