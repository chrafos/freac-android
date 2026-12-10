# BoCA runtime shared library target (libboca-1.0.so) for Android arm64-v8a
# Shared so downloaded/modular component .so plugins can resolve BoCA + smooth symbols dynamically.

set(BOCA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/boca")
set(BOCA_INCLUDE_DIR "${BOCA_ROOT}/include")
set(BOCA_RUNTIME_DIR "${BOCA_ROOT}/runtime")

set(BOCA_RUNTIME_SOURCES
    ${BOCA_RUNTIME_DIR}/application/external/configlayer.cpp
    ${BOCA_RUNTIME_DIR}/application/external/decodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/external/encodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/external/posix/decodercomponentfile.cpp
    ${BOCA_RUNTIME_DIR}/application/external/posix/decodercomponentstdio.cpp
    ${BOCA_RUNTIME_DIR}/application/external/posix/encodercomponentfile.cpp
    ${BOCA_RUNTIME_DIR}/application/external/posix/encodercomponentstdio.cpp
    ${BOCA_RUNTIME_DIR}/application/external/posix/utilities.cpp

    ${BOCA_RUNTIME_DIR}/application/component.cpp
    ${BOCA_RUNTIME_DIR}/application/componentspecs.cpp
    ${BOCA_RUNTIME_DIR}/application/decodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/deviceinfocomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/dspcomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/encodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/extensioncomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/muxercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/outputcomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/playlistcomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/registry.cpp
    ${BOCA_RUNTIME_DIR}/application/streamcomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/taggercomponent.cpp
    ${BOCA_RUNTIME_DIR}/application/verifiercomponent.cpp

    ${BOCA_RUNTIME_DIR}/common/communication/application.cpp
    ${BOCA_RUNTIME_DIR}/common/communication/engine.cpp
    ${BOCA_RUNTIME_DIR}/common/communication/joblist.cpp
    ${BOCA_RUNTIME_DIR}/common/communication/menu.cpp
    ${BOCA_RUNTIME_DIR}/common/communication/settings.cpp

    ${BOCA_RUNTIME_DIR}/common/metadata/device.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/format.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/info.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/mcdi.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/picture.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/picturedata.cpp
    ${BOCA_RUNTIME_DIR}/common/metadata/track.cpp

    ${BOCA_RUNTIME_DIR}/common/config.cpp
    ${BOCA_RUNTIME_DIR}/common/configlayer.cpp
    ${BOCA_RUNTIME_DIR}/common/formatconverter.cpp
    ${BOCA_RUNTIME_DIR}/common/i18n.cpp
    ${BOCA_RUNTIME_DIR}/common/protocol.cpp
    ${BOCA_RUNTIME_DIR}/common/utilities.cpp

    ${BOCA_RUNTIME_DIR}/component/component.cpp
    ${BOCA_RUNTIME_DIR}/component/decodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/deviceinfocomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/dspcomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/encodercomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/extensioncomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/muxercomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/outputcomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/playlistcomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/streamcomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/taggercomponent.cpp
    ${BOCA_RUNTIME_DIR}/component/verifiercomponent.cpp

    ${BOCA_RUNTIME_DIR}/core/core.cpp
    ${BOCA_RUNTIME_DIR}/core/main.cpp
)

add_library(boca SHARED ${BOCA_RUNTIME_SOURCES})

set_target_properties(boca PROPERTIES
    OUTPUT_NAME "boca-1.0"
)

target_include_directories(boca
    PUBLIC
        ${BOCA_INCLUDE_DIR}
)

target_compile_definitions(boca
    PRIVATE
        BOCA_CDK_BUILD=1
)

# Hot-path PCM channel/byte-order conversion stays -O3
set_source_files_properties(
    ${BOCA_RUNTIME_DIR}/common/utilities.cpp
    PROPERTIES COMPILE_OPTIONS "-O3;-march=armv8-a+simd"
)

# Export smooth_core symbols through libboca-1.0.so only where needed,
# or allow component plugins to link smooth_core directly alongside boca.
target_link_libraries(boca
    PUBLIC
        smooth_core
    PRIVATE
        log
        dl
)

freac_apply_size_flags(boca)
