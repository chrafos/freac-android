# Headless smooth_core static library + bundled support libraries for Android arm64-v8a

set(SMOOTH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/smooth")
set(SMOOTH_INCLUDE_DIR "${SMOOTH_ROOT}/include")
set(SMOOTH_SUPPORT_DIR "${SMOOTH_INCLUDE_DIR}/support")

# --- Bundled zlib ---
add_library(smooth_zlib STATIC
    ${SMOOTH_ROOT}/libraries/zlib/adler32.c
    ${SMOOTH_ROOT}/libraries/zlib/compress.c
    ${SMOOTH_ROOT}/libraries/zlib/crc32.c
    ${SMOOTH_ROOT}/libraries/zlib/deflate.c
    ${SMOOTH_ROOT}/libraries/zlib/infback.c
    ${SMOOTH_ROOT}/libraries/zlib/inffast.c
    ${SMOOTH_ROOT}/libraries/zlib/inflate.c
    ${SMOOTH_ROOT}/libraries/zlib/inftrees.c
    ${SMOOTH_ROOT}/libraries/zlib/trees.c
    ${SMOOTH_ROOT}/libraries/zlib/uncompr.c
    ${SMOOTH_ROOT}/libraries/zlib/zutil.c
)
target_include_directories(smooth_zlib PUBLIC ${SMOOTH_SUPPORT_DIR}/zlib)
target_compile_definitions(smooth_zlib PRIVATE HAVE_UNISTD_H=1)
freac_apply_perf_flags(smooth_zlib)

# --- Bundled libbz2 ---
add_library(smooth_libbz2 STATIC
    ${SMOOTH_ROOT}/libraries/libbz2/blocksort.c
    ${SMOOTH_ROOT}/libraries/libbz2/bzlib.c
    ${SMOOTH_ROOT}/libraries/libbz2/compress.c
    ${SMOOTH_ROOT}/libraries/libbz2/crctable.c
    ${SMOOTH_ROOT}/libraries/libbz2/decompress.c
    ${SMOOTH_ROOT}/libraries/libbz2/huffman.c
    ${SMOOTH_ROOT}/libraries/libbz2/randtable.c
)
target_include_directories(smooth_libbz2 PUBLIC ${SMOOTH_SUPPORT_DIR}/libbz2 PRIVATE ${SMOOTH_ROOT}/libraries/libbz2)
freac_apply_size_flags(smooth_libbz2)

# --- Bundled libiconv (covers all codepages on Android API 26 where Bionic lacks iconv_open) ---
add_library(smooth_libiconv STATIC
    ${SMOOTH_ROOT}/libraries/libiconv/iconv.c
    ${SMOOTH_ROOT}/libraries/libiconv/localcharset.c
)
target_include_directories(smooth_libiconv PRIVATE ${SMOOTH_SUPPORT_DIR}/libiconv ${SMOOTH_ROOT}/libraries/libiconv)
target_compile_definitions(smooth_libiconv PRIVATE BUILDING_LIBICONV=1)
target_compile_options(smooth_libiconv PRIVATE -Wno-pointer-to-int-cast -Wno-unused-variable -Wno-unused-function -Wno-incompatible-pointer-types)
freac_apply_size_flags(smooth_libiconv)

# --- Bundled libxml2 ---
add_library(smooth_libxml2 STATIC
    ${SMOOTH_ROOT}/libraries/libxml2/buf.c
    ${SMOOTH_ROOT}/libraries/libxml2/chvalid.c
    ${SMOOTH_ROOT}/libraries/libxml2/dict.c
    ${SMOOTH_ROOT}/libraries/libxml2/encoding.c
    ${SMOOTH_ROOT}/libraries/libxml2/entities.c
    ${SMOOTH_ROOT}/libraries/libxml2/error.c
    ${SMOOTH_ROOT}/libraries/libxml2/globals.c
    ${SMOOTH_ROOT}/libraries/libxml2/hash.c
    ${SMOOTH_ROOT}/libraries/libxml2/list.c
    ${SMOOTH_ROOT}/libraries/libxml2/parser.c
    ${SMOOTH_ROOT}/libraries/libxml2/parserInternals.c
    ${SMOOTH_ROOT}/libraries/libxml2/SAX2.c
    ${SMOOTH_ROOT}/libraries/libxml2/threads.c
    ${SMOOTH_ROOT}/libraries/libxml2/tree.c
    ${SMOOTH_ROOT}/libraries/libxml2/uri.c
    ${SMOOTH_ROOT}/libraries/libxml2/valid.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlIO.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlmemory.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlreader.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlsave.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlstring.c
    ${SMOOTH_ROOT}/libraries/libxml2/xmlwriter.c
)
target_include_directories(smooth_libxml2 PUBLIC ${SMOOTH_SUPPORT_DIR}/libxml2 PRIVATE ${SMOOTH_ROOT}/libraries/libxml2/include ${SMOOTH_SUPPORT_DIR}/libiconv/libiconv)
target_compile_definitions(smooth_libxml2 PUBLIC LIBXML_STATIC=1 PRIVATE NOLIBTOOL=1 HAVE_STDINT_H=1)
target_link_libraries(smooth_libxml2 PUBLIC smooth_libiconv)
freac_apply_size_flags(smooth_libxml2)

# --- Bundled libjpeg (album art decoding) ---
add_library(smooth_libjpeg STATIC
    ${SMOOTH_ROOT}/libraries/libjpeg/jaricom.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcapimin.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcapistd.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jccoefct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jccolor.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcdctmgr.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jchuff.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcinit.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcmainct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcmarker.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcmaster.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcomapi.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcparam.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcprepct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jcsample.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jctrans.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdapimin.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdapistd.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdarith.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdatadst.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdatasrc.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdcoefct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdcolor.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jddctmgr.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdhuff.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdinput.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdmainct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdmarker.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdmaster.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdmerge.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdpostct.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdsample.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jdtrans.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jerror.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jfdctflt.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jfdctfst.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jfdctint.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jidctflt.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jidctfst.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jidctint.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jmemmgr.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jmemnobs.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jquant1.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jquant2.c
    ${SMOOTH_ROOT}/libraries/libjpeg/jutils.c
)
target_include_directories(smooth_libjpeg PUBLIC ${SMOOTH_SUPPORT_DIR}/libjpeg PRIVATE ${SMOOTH_ROOT}/libraries/libjpeg)
freac_apply_size_flags(smooth_libjpeg)

# --- Bundled libpng (album art decoding) ---
add_library(smooth_libpng STATIC
    ${SMOOTH_ROOT}/libraries/libpng/png.c
    ${SMOOTH_ROOT}/libraries/libpng/pngerror.c
    ${SMOOTH_ROOT}/libraries/libpng/pngget.c
    ${SMOOTH_ROOT}/libraries/libpng/pngmem.c
    ${SMOOTH_ROOT}/libraries/libpng/pngpread.c
    ${SMOOTH_ROOT}/libraries/libpng/pngread.c
    ${SMOOTH_ROOT}/libraries/libpng/pngrio.c
    ${SMOOTH_ROOT}/libraries/libpng/pngrtran.c
    ${SMOOTH_ROOT}/libraries/libpng/pngrutil.c
    ${SMOOTH_ROOT}/libraries/libpng/pngset.c
    ${SMOOTH_ROOT}/libraries/libpng/pngtrans.c
    ${SMOOTH_ROOT}/libraries/libpng/pngwio.c
    ${SMOOTH_ROOT}/libraries/libpng/pngwrite.c
    ${SMOOTH_ROOT}/libraries/libpng/pngwtran.c
    ${SMOOTH_ROOT}/libraries/libpng/pngwutil.c
)
target_include_directories(smooth_libpng PUBLIC ${SMOOTH_SUPPORT_DIR}/libpng PRIVATE ${SMOOTH_ROOT}/libraries/libpng)
target_compile_definitions(smooth_libpng PRIVATE PNG_ARM_NEON_OPT=0)
target_link_libraries(smooth_libpng PUBLIC smooth_zlib)
freac_apply_size_flags(smooth_libpng)

# --- Bundled libwebp (album art decoding, arm64 NEON enabled) ---
add_library(smooth_libwebp STATIC
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/alpha_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/buffer_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/frame_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/idec_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/io_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/quant_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/tree_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/vp8_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/vp8l_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dec/webp_dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/demux/anim_decode.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/demux/demux.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/alpha_processing.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/alpha_processing_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/cost.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/cost_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/cpu.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/dec.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/dec_clip_tables.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/dec_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/filters.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/filters_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/lossless.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/lossless_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/rescaler.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/rescaler_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/upsampling.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/upsampling_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/yuv.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/dsp/yuv_neon.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/bit_reader_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/color_cache_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/filters_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/huffman_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/quant_levels_dec_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/random_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/rescaler_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/thread_utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/src/utils/utils.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv_cpu.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv_csp.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv_dsp.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv_gamma.c
    ${SMOOTH_ROOT}/libraries/libwebp/sharpyuv/sharpyuv_neon.c
)
target_include_directories(smooth_libwebp PUBLIC ${SMOOTH_SUPPORT_DIR}/libwebp PRIVATE ${SMOOTH_ROOT}/libraries/libwebp)
freac_apply_size_flags(smooth_libwebp)

# --- Headless smooth_core static library ---
set(SMOOTH_CORE_SOURCES
    ${SMOOTH_ROOT}/classes/backends/backend.cpp
    ${SMOOTH_ROOT}/classes/backends/platform.cpp

    ${SMOOTH_ROOT}/classes/basic/object.cpp
    ${SMOOTH_ROOT}/classes/basic/objecttype.cpp
    ${SMOOTH_ROOT}/classes/basic/setup.cpp

    ${SMOOTH_ROOT}/classes/errors/error.cpp
    ${SMOOTH_ROOT}/classes/errors/success.cpp
    ${SMOOTH_ROOT}/classes/errors/fs/endoffile.cpp
    ${SMOOTH_ROOT}/classes/errors/fs/filenotfound.cpp
    ${SMOOTH_ROOT}/classes/errors/misc/permissiondenied.cpp

    ${SMOOTH_ROOT}/classes/files/directory.cpp
    ${SMOOTH_ROOT}/classes/files/file.cpp

    ${SMOOTH_ROOT}/classes/graphics/bitmap.cpp
    ${SMOOTH_ROOT}/classes/graphics/color.cpp
    ${SMOOTH_ROOT}/classes/graphics/font.cpp
    ${SMOOTH_ROOT}/classes/graphics/surface.cpp
    ${SMOOTH_ROOT}/classes/graphics/backends/bitmapbackend.cpp
    ${SMOOTH_ROOT}/classes/graphics/backends/fontbackend.cpp
    ${SMOOTH_ROOT}/classes/graphics/backends/surfacebackend.cpp
    ${SMOOTH_ROOT}/classes/graphics/backends/headless/bitmapheadless.cpp
    ${SMOOTH_ROOT}/classes/graphics/forms/rect.cpp
    ${SMOOTH_ROOT}/classes/graphics/imageloader/imageloader.cpp
    ${SMOOTH_ROOT}/classes/graphics/imageloader/jpeg.cpp
    ${SMOOTH_ROOT}/classes/graphics/imageloader/pci.cpp
    ${SMOOTH_ROOT}/classes/graphics/imageloader/png.cpp
    ${SMOOTH_ROOT}/classes/graphics/imageloader/webp.cpp
    ${SMOOTH_ROOT}/classes/graphics/modifiers/fontsize.cpp
    ${SMOOTH_ROOT}/classes/graphics/modifiers/righttoleft.cpp

    ${SMOOTH_ROOT}/classes/gui/headless_stubs.cpp

    ${SMOOTH_ROOT}/classes/i18n/language.cpp
    ${SMOOTH_ROOT}/classes/i18n/number.cpp
    ${SMOOTH_ROOT}/classes/i18n/section.cpp
    ${SMOOTH_ROOT}/classes/i18n/translator.cpp
    ${SMOOTH_ROOT}/classes/i18n/translator_internal.cpp

    ${SMOOTH_ROOT}/classes/io/driver.cpp
    ${SMOOTH_ROOT}/classes/io/filter.cpp
    ${SMOOTH_ROOT}/classes/io/instream.cpp
    ${SMOOTH_ROOT}/classes/io/outstream.cpp
    ${SMOOTH_ROOT}/classes/io/stream.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_ansi.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_fd.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_https.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_memory.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_posix.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_socket.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_socks4.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_socks5.cpp
    ${SMOOTH_ROOT}/classes/io/drivers/driver_zero.cpp
    ${SMOOTH_ROOT}/classes/io/filters/filter_bzip2.cpp
    ${SMOOTH_ROOT}/classes/io/filters/filter_xor.cpp

    ${SMOOTH_ROOT}/classes/misc/args.cpp
    ${SMOOTH_ROOT}/classes/misc/array.cpp
    ${SMOOTH_ROOT}/classes/misc/binary.cpp
    ${SMOOTH_ROOT}/classes/misc/config.cpp
    ${SMOOTH_ROOT}/classes/misc/datetime.cpp
    ${SMOOTH_ROOT}/classes/misc/math.cpp
    ${SMOOTH_ROOT}/classes/misc/memory.cpp
    ${SMOOTH_ROOT}/classes/misc/number.cpp
    ${SMOOTH_ROOT}/classes/misc/string.cpp
    ${SMOOTH_ROOT}/classes/misc/string_case.cpp
    ${SMOOTH_ROOT}/classes/misc/encoding/base64.cpp
    ${SMOOTH_ROOT}/classes/misc/encoding/urlencode.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc16.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc32.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc64.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/md5.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/sha1.cpp

    ${SMOOTH_ROOT}/classes/net/protocols/file.cpp
    ${SMOOTH_ROOT}/classes/net/protocols/http.cpp
    ${SMOOTH_ROOT}/classes/net/protocols/protocol.cpp

    ${SMOOTH_ROOT}/classes/system/console.cpp
    ${SMOOTH_ROOT}/classes/system/cpu.cpp
    ${SMOOTH_ROOT}/classes/system/dynamicloader.cpp
    ${SMOOTH_ROOT}/classes/system/event.cpp
    ${SMOOTH_ROOT}/classes/system/screen.cpp
    ${SMOOTH_ROOT}/classes/system/system.cpp
    ${SMOOTH_ROOT}/classes/system/timer.cpp
    ${SMOOTH_ROOT}/classes/system/backends/eventbackend.cpp
    ${SMOOTH_ROOT}/classes/system/backends/screenbackend.cpp
    ${SMOOTH_ROOT}/classes/system/backends/timerbackend.cpp
    ${SMOOTH_ROOT}/classes/system/backends/threads/timerthreads.cpp

    ${SMOOTH_ROOT}/classes/threads/access.cpp
    ${SMOOTH_ROOT}/classes/threads/mutex.cpp
    ${SMOOTH_ROOT}/classes/threads/rwlock.cpp
    ${SMOOTH_ROOT}/classes/threads/semaphore.cpp
    ${SMOOTH_ROOT}/classes/threads/thread.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/mutexbackend.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/semaphorebackend.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/threadbackend.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/posix/mutexposix.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/posix/semaphoreposix.cpp
    ${SMOOTH_ROOT}/classes/threads/backends/posix/threadposix.cpp

    ${SMOOTH_ROOT}/classes/xml/attribute.cpp
    ${SMOOTH_ROOT}/classes/xml/document.cpp
    ${SMOOTH_ROOT}/classes/xml/node.cpp

    ${SMOOTH_ROOT}/misc/codecs.cpp
    ${SMOOTH_ROOT}/misc/init.cpp
    ${SMOOTH_ROOT}/misc/pciio.cpp
)

add_library(smooth_core SHARED ${SMOOTH_CORE_SOURCES})

set_target_properties(smooth_core PROPERTIES
    OUTPUT_NAME "smooth-0.9"
)

target_include_directories(smooth_core
    PUBLIC
        ${SMOOTH_INCLUDE_DIR}
        ${SMOOTH_SUPPORT_DIR}
        ${SMOOTH_SUPPORT_DIR}/libiconv/libiconv
        ${SMOOTH_SUPPORT_DIR}/libxml2
        ${SMOOTH_SUPPORT_DIR}/libbz2
        ${SMOOTH_SUPPORT_DIR}/zlib
)

target_compile_definitions(smooth_core
    PRIVATE
        SMOOTH_DLL=1
        BUILDING_LIBICONV=1
    PUBLIC
        SMOOTH_HEADLESS=1
        _FILE_OFFSET_BITS=64
)

# Hot-path hash/encoding units stay -O3 even when smooth_core defaults to -Oz
set_source_files_properties(
    ${SMOOTH_ROOT}/classes/misc/encoding/base64.cpp
    ${SMOOTH_ROOT}/classes/misc/encoding/urlencode.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc16.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc32.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/crc64.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/md5.cpp
    ${SMOOTH_ROOT}/classes/misc/hash/sha1.cpp
    PROPERTIES COMPILE_OPTIONS "-O3;-march=armv8-a+simd"
)

target_link_libraries(smooth_core
    PRIVATE
        smooth_zlib
        smooth_libbz2
        smooth_libiconv
        smooth_libxml2
        smooth_libjpeg
        smooth_libpng
        smooth_libwebp
    PUBLIC
        dl
        m
)

freac_apply_size_flags(smooth_core)
