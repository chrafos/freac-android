# BoCA Components & Module Packs for Android arm64-v8a
#
# Architecture:
# 1. Built-in / Core Static Components (no external codec .so needed, linked into freac_components_core):
#    - Output:   boca_output_aaudio (AAudio lock-free ringbuffer player)
#    - Decoders: wave, aiff, au, voc, alac (bundled libalac), cuesheet
#    - DSPs:     format, channels, volume, hdcd (bundled libhdcd), surround (bundled libfreesurround + kiss_fft)
#    - Taggers:  id3v1, id3v2 (bundled id3lib + smooth_zlib), apev2, riff, cart, tocplist
#    - Playlist: m3u, pls, cuesheet, vclt, wpl, xspf (bundled libxspf + expat + uriparser)
#    - Verifier: md5
#
# 2. Core Codec BoCA Components (built as individual libboca_<type>_<name>.so or static hooks;
#    runtime-load codec libs libFLAC.so, libmp3lame.so, libmpg123.so, libogg.so, libvorbis.so,
#    libopus.so, libfdk-aac.so, libmp4v2.so, libsamplerate.so, librubberband.so via LoadCodecDLL):
#    - Decoders: flac, mpg123, vorbis, opus, fdkaac, sndfile, faad2, mad, lame
#    - Encoders: flac, lame, vorbis, opus, fdkaac, sndfile, sndfile_wave, faac, voaacenc, meh
#    - Muxers:   ogg, mp4
#    - Taggers:  flac, vorbis, mp4
#    - DSPs:     resample, rubberband
#
# 3. Optional / Downloadable Module Pack Targets (separate .so / pack zips, loaded from appData/boca):
#    - Pack "ai-denoise":    boca_dsp_rnnoise (needs librnnoise.so)
#    - Pack "extra-codecs":  boca_decoder_bonk, boca_encoder_bonk, boca_decoder_mac, boca_encoder_mac,
#                            boca_decoder_speex, boca_encoder_speex
#    - Pack "cd-ripper":     boca_decoder_cdio, boca_deviceinfo_cdio, boca_decoder_cdparanoia,
#                            boca_deviceinfo_cdparanoia, freac_verifier_accuraterip
#                            (enabled when -DFREAC_BUILD_CD_PACK=ON and libcdio/cdparanoia headers exist)

set(BOCA_COMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/boca/components")
set(FREAC_COMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/components")
set(BOCA_SUPPORT_INC "${CMAKE_CURRENT_SOURCE_DIR}/boca/include/support")
set(FREAC_ANDROID_CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android/core")

option(FREAC_ANDROID_STATIC_BUILTIN_COMPONENTS "Link dependency-free built-in BoCA components + AAudio statically" ON)
option(FREAC_ANDROID_BUILD_CODEC_WRAPPERS "Build BoCA codec component .so wrappers (using boca/include/support headers)" ON)
option(FREAC_ANDROID_BUILD_OPTIONAL_PACKS "Build optional BoCA module pack wrappers (rnnoise, bonk, mac, speex)" ON)
option(FREAC_ANDROID_BUILD_CD_PACK "Build USB OTG CD ripper pack (requires libcdio/cdparanoia sysroot headers)" OFF)

# ---------------------------------------------------------------------------
# Bundled third-party static libraries inside BoCA component trees
# ---------------------------------------------------------------------------

# 1) Apple ALAC decoder (decoder/alac/alac) -> -O3 NEON
add_library(boca_alac_codec STATIC
    ${BOCA_COMP_DIR}/decoder/alac/alac/ALACDecoder.cpp
    ${BOCA_COMP_DIR}/decoder/alac/alac/ag_dec.c
    ${BOCA_COMP_DIR}/decoder/alac/alac/ALACBitUtilities.c
    ${BOCA_COMP_DIR}/decoder/alac/alac/dp_dec.c
    ${BOCA_COMP_DIR}/decoder/alac/alac/EndianPortable.c
    ${BOCA_COMP_DIR}/decoder/alac/alac/matrix_dec.c
)
target_include_directories(boca_alac_codec PUBLIC ${BOCA_COMP_DIR}/decoder/alac/alac)
target_compile_options(boca_alac_codec PRIVATE -Wno-multichar -funroll-loops)
freac_apply_perf_flags(boca_alac_codec)

# 2) HDCD DSP decoder (dsp/hdcd/libhdcd) -> -O3 NEON
add_library(boca_hdcd_codec STATIC
    ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd/hdcd_analyze_tonegen.c
    ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd/hdcd_decode2.c
    ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd/hdcd_libversion.c
    ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd/hdcd_simple.c
    ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd/hdcd_strings.c
)
target_include_directories(boca_hdcd_codec PUBLIC ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd)
freac_apply_perf_flags(boca_hdcd_codec)

# 3) FreeSurround + kiss_fft (dsp/surround/freesurround) -> -O3 NEON
add_library(boca_freesurround_codec STATIC
    ${BOCA_COMP_DIR}/dsp/surround/freesurround/channelmaps.cpp
    ${BOCA_COMP_DIR}/dsp/surround/freesurround/freesurround_decoder.cpp
    ${BOCA_COMP_DIR}/dsp/surround/freesurround/kiss_fft/kiss_fft.c
    ${BOCA_COMP_DIR}/dsp/surround/freesurround/kiss_fft/kiss_fftr.c
)
target_include_directories(boca_freesurround_codec PUBLIC
    ${BOCA_COMP_DIR}/dsp/surround/freesurround
    ${BOCA_COMP_DIR}/dsp/surround/freesurround/kiss_fft
)
target_compile_definitions(boca_freesurround_codec PUBLIC kiss_fft_scalar=double)
target_compile_options(boca_freesurround_codec PRIVATE -Wno-unused-variable)
freac_apply_perf_flags(boca_freesurround_codec)

# 4) id3lib (tagger/id3v2/id3) -> size optimized
add_library(boca_id3lib STATIC
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/container.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/container_find.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/container_impl.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/container_parse.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/container_render.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field_binary.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field_frames.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field_integer.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field_string_ascii.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/field_string_unicode.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/frame.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/frame_impl.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/frame_parse.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/frame_render.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/globals.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/header.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/header_frame.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/header_tag.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/helpers.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/io.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/io_decorators.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/io_helpers.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/misc_support.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/mp3_parse.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/spec.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_file.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_impl.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_parse.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_parse_lyrics3.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_parse_musicmatch.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_parse_v1.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/tag_render.cpp
    ${BOCA_COMP_DIR}/tagger/id3v2/id3/utils.cpp
)
target_include_directories(boca_id3lib PUBLIC ${BOCA_COMP_DIR}/tagger/id3v2/id3)
target_compile_definitions(boca_id3lib PUBLIC ID3LIB_LINKOPTION=LINKOPTION_STATIC PRIVATE HAVE_CONFIG_H=1)
target_link_libraries(boca_id3lib PUBLIC smooth_zlib)
freac_apply_size_flags(boca_id3lib)

# 5) XSPF + Expat + uriparser (playlist/xspf) -> size optimized
add_library(boca_xspf_deps STATIC
    ${BOCA_COMP_DIR}/playlist/xspf/expat/xmlparse.c
    ${BOCA_COMP_DIR}/playlist/xspf/expat/xmlrole.c
    ${BOCA_COMP_DIR}/playlist/xspf/expat/xmltok.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriCommon.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriCompare.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriEscape.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriFile.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriIp4.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriIp4Base.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriMemory.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriNormalize.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriNormalizeBase.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriParse.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriParseBase.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriQuery.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriRecompose.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriResolve.c
    ${BOCA_COMP_DIR}/playlist/xspf/uriparser/UriShorten.c
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfChunkCallback.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfData.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfDataWriter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfDateTime.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfExtension.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfExtensionReader.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfExtensionReaderFactory.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfExtensionWriter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfIndentFormatter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfProps.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfPropsWriter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfReader.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfReaderCallback.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfSeamlessFormatter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfSkipExtensionReader.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfStrictReaderCallback.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfToolbox.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfTrack.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfTrackWriter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfWriter.cpp
    ${BOCA_COMP_DIR}/playlist/xspf/xspf/XspfXmlFormatter.cpp
)
target_include_directories(boca_xspf_deps PUBLIC
    ${BOCA_COMP_DIR}/playlist/xspf
    ${BOCA_COMP_DIR}/playlist/xspf/expat
)
target_compile_definitions(boca_xspf_deps PRIVATE HAVE_EXPAT_CONFIG_H=1 XML_POOR_ENTROPY=1)
freac_apply_size_flags(boca_xspf_deps)

# ---------------------------------------------------------------------------
# Headless ConfigID library shared across static/dynamic BoCA components
# ---------------------------------------------------------------------------
add_library(boca_headless_config STATIC
    ${FREAC_ANDROID_CORE_DIR}/component_config_ids.cpp
)
target_include_directories(boca_headless_config PUBLIC ${FREAC_ANDROID_CORE_DIR})
target_link_libraries(boca_headless_config PUBLIC boca smooth_core)
freac_apply_size_flags(boca_headless_config)

# ---------------------------------------------------------------------------
# Helper macro for dynamic BoCA component .so targets (libboca_<type>_<name>.so)
# ---------------------------------------------------------------------------
function(boca_add_dynamic_component target_name out_name)
    cmake_parse_arguments(ARG "PERF" "" "SOURCES;INCLUDES;DEFS;LIBS" ${ARGN})

    add_library(${target_name} SHARED ${ARG_SOURCES})
    set_target_properties(${target_name} PROPERTIES
        OUTPUT_NAME "${out_name}"
        PREFIX "lib"
    )
    target_include_directories(${target_name} PRIVATE
        ${BOCA_SUPPORT_INC}
        ${FREAC_ANDROID_CORE_DIR}
        ${ARG_INCLUDES}
    )
    target_compile_definitions(${target_name} PRIVATE
        BOCA_HEADLESS_CONFIG=1
        BOCA_COMPONENT_BUILD=1
        ${ARG_DEFS}
    )
    target_link_libraries(${target_name} PRIVATE
        boca
        boca_headless_config
        smooth_core
        log
        dl
        ${ARG_LIBS}
    )
    if(ARG_PERF)
        freac_apply_perf_flags(${target_name})
    else()
        freac_apply_size_flags(${target_name})
    endif()
endfunction()

# ---------------------------------------------------------------------------
# 1. Built-in Dependency-Free Static Components + AAudio Output
# ---------------------------------------------------------------------------
if(FREAC_ANDROID_STATIC_BUILTIN_COMPONENTS)
    set(BOCA_STATIC_BUILTIN_SOURCES
        # Output
        ${BOCA_COMP_DIR}/output/aaudio/aaudio.cpp

        # Built-in Decoders
        ${BOCA_COMP_DIR}/decoder/wave/wave.cpp
        ${BOCA_COMP_DIR}/decoder/aiff/aiff.cpp
        ${BOCA_COMP_DIR}/decoder/au/au.cpp
        ${BOCA_COMP_DIR}/decoder/voc/voc.cpp
        ${BOCA_COMP_DIR}/decoder/alac/alac.cpp
        ${BOCA_COMP_DIR}/decoder/cuesheet/cuesheet.cpp

        # Built-in DSPs
        ${BOCA_COMP_DIR}/dsp/format/format.cpp
        ${BOCA_COMP_DIR}/dsp/channels/channels.cpp
        ${BOCA_COMP_DIR}/dsp/volume/volume.cpp
        ${BOCA_COMP_DIR}/dsp/hdcd/hdcd.cpp
        ${BOCA_COMP_DIR}/dsp/surround/surround.cpp

        # Built-in Taggers
        ${BOCA_COMP_DIR}/tagger/id3v1/id3v1.cpp
        ${BOCA_COMP_DIR}/tagger/id3v2/id3v2.cpp
        ${BOCA_COMP_DIR}/tagger/apev2/apev2.cpp
        ${BOCA_COMP_DIR}/tagger/riff/riff.cpp
        ${BOCA_COMP_DIR}/tagger/cart/cart.cpp
        ${BOCA_COMP_DIR}/tagger/tocplist/tocplist.cpp

        # Built-in Playlists
        ${BOCA_COMP_DIR}/playlist/m3u/m3u.cpp
        ${BOCA_COMP_DIR}/playlist/pls/pls.cpp
        ${BOCA_COMP_DIR}/playlist/cuesheet/cuesheet.cpp
        ${BOCA_COMP_DIR}/playlist/vclt/vclt.cpp
        ${BOCA_COMP_DIR}/playlist/wpl/wpl.cpp
        ${BOCA_COMP_DIR}/playlist/xspf/xspf.cpp

        # Built-in Verifier
        ${BOCA_COMP_DIR}/verifier/md5/md5.cpp
    )

    add_library(freac_components_builtin OBJECT ${BOCA_STATIC_BUILTIN_SOURCES})

    # Assign unique AttachDLL/DetachDLL tag per component TU in case any static TU includes <smooth/dll.h>
    set(_idx 0)
    foreach(_src IN LISTS BOCA_STATIC_BUILTIN_SOURCES)
        set_source_files_properties(${_src} PROPERTIES
            COMPILE_DEFINITIONS "BOCA_COMPONENT_UNIQUE_TAG=builtin_${_idx}"
        )
        math(EXPR _idx "${_idx} + 1")
    endforeach()

    target_include_directories(freac_components_builtin
        PRIVATE
            ${FREAC_ANDROID_CORE_DIR}
            ${BOCA_COMP_DIR}/decoder/alac
            ${BOCA_COMP_DIR}/dsp/hdcd/libhdcd
            ${BOCA_COMP_DIR}/dsp/surround/freesurround
            ${BOCA_COMP_DIR}/tagger/id3v2/id3
            ${BOCA_COMP_DIR}/playlist/xspf
            ${BOCA_COMP_DIR}/playlist/xspf/expat
    )

    target_compile_definitions(freac_components_builtin
        PRIVATE
            BOCA_STATIC_COMPONENT_BUILD=1
            BOCA_HEADLESS_CONFIG=1
    )

    # Hot-loop DSP & PCM conversion built-ins stay -O3 ARMv8 NEON
    set_source_files_properties(
        ${BOCA_COMP_DIR}/dsp/format/format.cpp
        ${BOCA_COMP_DIR}/dsp/channels/channels.cpp
        ${BOCA_COMP_DIR}/dsp/volume/volume.cpp
        ${BOCA_COMP_DIR}/dsp/hdcd/hdcd.cpp
        ${BOCA_COMP_DIR}/dsp/surround/surround.cpp
        ${BOCA_COMP_DIR}/decoder/alac/alac.cpp
        ${BOCA_COMP_DIR}/verifier/md5/md5.cpp
        PROPERTIES COMPILE_OPTIONS "-O3;-march=armv8-a+simd"
    )

    target_link_libraries(freac_components_builtin
        PUBLIC
            boca
            boca_headless_config
            boca_alac_codec
            boca_hdcd_codec
            boca_freesurround_codec
            boca_id3lib
            boca_xspf_deps
            aaudio
    )

    # Disable per-TU -fvisibility=hidden / ThinLTO stripping on static component registrars;
    # OBJECT library ensures every StaticComponentRegistrar_* constructor links into the JNI .so.
    freac_apply_size_flags(freac_components_builtin)
endif()

# ---------------------------------------------------------------------------
# 2. Core Codec BoCA Component Wrappers (nativeLibraryDir: libboca_*.so)
#    Each loads its underlying codec library via LoadCodecDLL("...").
# ---------------------------------------------------------------------------
if(FREAC_ANDROID_BUILD_CODEC_WRAPPERS)
    # Decoders
    boca_add_dynamic_component(boca_decoder_flac boca_decoder_flac PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/flac/flac.cpp ${BOCA_COMP_DIR}/decoder/flac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_mpg123 boca_decoder_mpg123 PERF
        SOURCES
            ${BOCA_COMP_DIR}/decoder/mpg123/mpg123.cpp
            ${BOCA_COMP_DIR}/decoder/mpg123/dllinterface.cpp
            ${BOCA_COMP_DIR}/shared/mp3frame.cpp
            ${BOCA_COMP_DIR}/shared/vbrtag.cpp
    )
    boca_add_dynamic_component(boca_decoder_vorbis boca_decoder_vorbis PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/vorbis/vorbis.cpp ${BOCA_COMP_DIR}/decoder/vorbis/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_opus boca_decoder_opus PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/opus/opus.cpp ${BOCA_COMP_DIR}/decoder/opus/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_fdkaac boca_decoder_fdkaac PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/fdkaac/fdkaac.cpp ${BOCA_COMP_DIR}/decoder/fdkaac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_faad2 boca_decoder_faad2 PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/faad2/faad2.cpp ${BOCA_COMP_DIR}/decoder/faad2/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_sndfile boca_decoder_sndfile PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/sndfile/sndfile.cpp ${BOCA_COMP_DIR}/decoder/sndfile/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_mad boca_decoder_mad PERF
        SOURCES
            ${BOCA_COMP_DIR}/decoder/mad/mad.cpp
            ${BOCA_COMP_DIR}/decoder/mad/dllinterface.cpp
            ${BOCA_COMP_DIR}/shared/mp3frame.cpp
            ${BOCA_COMP_DIR}/shared/vbrtag.cpp
    )
    boca_add_dynamic_component(boca_decoder_lame boca_decoder_lame PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/lame/lame.cpp ${BOCA_COMP_DIR}/decoder/lame/dllinterface.cpp
    )

    # Encoders
    boca_add_dynamic_component(boca_encoder_flac boca_encoder_flac PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/flac/flac.cpp ${BOCA_COMP_DIR}/encoder/flac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_lame boca_encoder_lame PERF
        SOURCES
            ${BOCA_COMP_DIR}/encoder/lame/lame.cpp
            ${BOCA_COMP_DIR}/encoder/lame/dllinterface.cpp
            ${BOCA_COMP_DIR}/encoder/lame/framecrc.cpp
            ${BOCA_COMP_DIR}/encoder/lame/repacker.cpp
            ${BOCA_COMP_DIR}/encoder/lame/worker.cpp
    )
    boca_add_dynamic_component(boca_encoder_vorbis boca_encoder_vorbis PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/vorbis/vorbis.cpp ${BOCA_COMP_DIR}/encoder/vorbis/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_opus boca_encoder_opus PERF
        SOURCES
            ${BOCA_COMP_DIR}/encoder/opus/opus.cpp
            ${BOCA_COMP_DIR}/encoder/opus/dllinterface.cpp
            ${BOCA_COMP_DIR}/encoder/opus/worker.cpp
    )
    boca_add_dynamic_component(boca_encoder_fdkaac boca_encoder_fdkaac PERF
        SOURCES
            ${BOCA_COMP_DIR}/encoder/fdkaac/fdkaac.cpp
            ${BOCA_COMP_DIR}/encoder/fdkaac/dllinterface.cpp
            ${BOCA_COMP_DIR}/encoder/fdkaac/worker.cpp
    )
    boca_add_dynamic_component(boca_encoder_faac boca_encoder_faac PERF
        SOURCES
            ${BOCA_COMP_DIR}/encoder/faac/faac.cpp
            ${BOCA_COMP_DIR}/encoder/faac/dllinterface.cpp
            ${BOCA_COMP_DIR}/encoder/faac/worker.cpp
    )
    boca_add_dynamic_component(boca_encoder_voaacenc boca_encoder_voaacenc PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/voaacenc/voaacenc.cpp ${BOCA_COMP_DIR}/encoder/voaacenc/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_sndfile boca_encoder_sndfile PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/sndfile/sndfile.cpp ${BOCA_COMP_DIR}/encoder/sndfile/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_sndfile_wave boca_encoder_sndfile_wave PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/sndfile/sndfile-wave.cpp ${BOCA_COMP_DIR}/encoder/sndfile/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_meh boca_encoder_meh
        SOURCES ${BOCA_COMP_DIR}/encoder/meh/meh.cpp
    )

    # Muxers
    boca_add_dynamic_component(boca_muxer_ogg boca_muxer_ogg
        SOURCES ${BOCA_COMP_DIR}/muxer/ogg/ogg.cpp ${BOCA_COMP_DIR}/muxer/ogg/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_muxer_mp4 boca_muxer_mp4
        SOURCES ${BOCA_COMP_DIR}/muxer/mp4/mp4.cpp ${BOCA_COMP_DIR}/muxer/mp4/dllinterface.cpp
    )

    # Taggers
    boca_add_dynamic_component(boca_tagger_flac boca_tagger_flac
        SOURCES ${BOCA_COMP_DIR}/tagger/flac/flac.cpp ${BOCA_COMP_DIR}/tagger/flac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_tagger_vorbis boca_tagger_vorbis
        SOURCES ${BOCA_COMP_DIR}/tagger/vorbis/vorbis.cpp ${BOCA_COMP_DIR}/tagger/vorbis/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_tagger_mp4 boca_tagger_mp4
        SOURCES ${BOCA_COMP_DIR}/tagger/mp4/mp4.cpp ${BOCA_COMP_DIR}/tagger/mp4/dllinterface.cpp
    )

    # DSPs (Resampler + Time/Pitch)
    boca_add_dynamic_component(boca_dsp_resample boca_dsp_resample PERF
        SOURCES ${BOCA_COMP_DIR}/dsp/resample/resample.cpp ${BOCA_COMP_DIR}/dsp/resample/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_dsp_rubberband boca_dsp_rubberband PERF
        SOURCES ${BOCA_COMP_DIR}/dsp/rubberband/rubberband.cpp ${BOCA_COMP_DIR}/dsp/rubberband/dllinterface.cpp
    )
endif()

# ---------------------------------------------------------------------------
# 3. Optional / Downloadable Module Pack Wrappers (staged into module zips)
# ---------------------------------------------------------------------------
if(FREAC_ANDROID_BUILD_OPTIONAL_PACKS)
    # Pack: AI Denoise (RNNoise)
    boca_add_dynamic_component(boca_dsp_rnnoise boca_dsp_rnnoise PERF
        SOURCES ${BOCA_COMP_DIR}/dsp/rnnoise/rnnoise.cpp ${BOCA_COMP_DIR}/dsp/rnnoise/dllinterface.cpp
    )

    # Pack: Extra Codecs (Bonk, Monkey's Audio MAC, Speex)
    boca_add_dynamic_component(boca_decoder_bonk boca_decoder_bonk PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/bonk/bonk.cpp ${BOCA_COMP_DIR}/decoder/bonk/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_bonk boca_encoder_bonk PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/bonk/bonk.cpp ${BOCA_COMP_DIR}/encoder/bonk/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_mac boca_decoder_mac PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/mac/mac.cpp ${BOCA_COMP_DIR}/decoder/mac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_mac boca_encoder_mac PERF
        SOURCES ${BOCA_COMP_DIR}/encoder/mac/mac.cpp ${BOCA_COMP_DIR}/encoder/mac/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_decoder_speex boca_decoder_speex PERF
        SOURCES ${BOCA_COMP_DIR}/decoder/speex/speex.cpp ${BOCA_COMP_DIR}/decoder/speex/dllinterface.cpp
    )
    boca_add_dynamic_component(boca_encoder_speex boca_encoder_speex PERF
        SOURCES
            ${BOCA_COMP_DIR}/encoder/speex/speex.cpp
            ${BOCA_COMP_DIR}/encoder/speex/dllinterface.cpp
            ${BOCA_COMP_DIR}/encoder/speex/worker.cpp
    )
endif()

# ---------------------------------------------------------------------------
# 4. USB OTG CD Ripper + AccurateRip Pack (gated by FREAC_ANDROID_BUILD_CD_PACK)
# ---------------------------------------------------------------------------
if(FREAC_ANDROID_BUILD_CD_PACK)
    boca_add_dynamic_component(boca_decoder_cdio boca_decoder_cdio
        SOURCES
            ${BOCA_COMP_DIR}/decoder/cdio/cdio.cpp
            ${BOCA_COMP_DIR}/decoder/cdio/info/cdinfo.cpp
            ${BOCA_COMP_DIR}/decoder/cdio/info/cdtext.cpp
        LIBS cdio cdio_cdda cdio_paranoia
    )
    boca_add_dynamic_component(boca_deviceinfo_cdio boca_deviceinfo_cdio
        SOURCES ${BOCA_COMP_DIR}/deviceinfo/cdio/cdio.cpp
        LIBS cdio
    )
    boca_add_dynamic_component(boca_decoder_cdparanoia boca_decoder_cdparanoia
        SOURCES ${BOCA_COMP_DIR}/decoder/cdparanoia/cdparanoia.cpp
        LIBS cdda_interface cdda_paranoia
    )
    boca_add_dynamic_component(boca_deviceinfo_cdparanoia boca_deviceinfo_cdparanoia
        SOURCES ${BOCA_COMP_DIR}/deviceinfo/cdparanoia/cdparanoia.cpp
        LIBS cdda_interface
    )
    boca_add_dynamic_component(freac_verifier_accuraterip freac_verifier_accuraterip
        SOURCES
            ${FREAC_COMP_DIR}/verifier/accuraterip/accuraterip.cpp
            ${FREAC_COMP_DIR}/verifier/accuraterip/algorithm.cpp
            ${FREAC_COMP_DIR}/verifier/accuraterip/database.cpp
            ${FREAC_COMP_DIR}/verifier/accuraterip/drive.cpp
            ${FREAC_COMP_DIR}/verifier/accuraterip/driveoffsets.cpp
        INCLUDES
            ${FREAC_COMP_DIR}/verifier/accuraterip
    )
endif()
