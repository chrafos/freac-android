# GUI-decoupled freac_core engine static library for Android arm64-v8a

set(FREAC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(FREAC_INCLUDE_DIR "${FREAC_ROOT}/include")
set(FREAC_SRC_DIR "${FREAC_ROOT}/src")
set(FREAC_ANDROID_CORE_DIR "${FREAC_ROOT}/android/core")

set(FREAC_CORE_SOURCES
    # Core metadata & app state
    ${FREAC_SRC_DIR}/freac.cpp
    ${FREAC_SRC_DIR}/config.cpp
    ${FREAC_SRC_DIR}/dllinterfaces.cpp
    ${FREAC_SRC_DIR}/player.cpp
    ${FREAC_SRC_DIR}/progress.cpp
    ${FREAC_SRC_DIR}/utilities.cpp

    # Audio conversion engine
    ${FREAC_SRC_DIR}/engine/component.cpp
    ${FREAC_SRC_DIR}/engine/converter.cpp
    ${FREAC_SRC_DIR}/engine/decoder.cpp
    ${FREAC_SRC_DIR}/engine/encoder.cpp
    ${FREAC_SRC_DIR}/engine/locking.cpp
    ${FREAC_SRC_DIR}/engine/processor.cpp
    ${FREAC_SRC_DIR}/engine/verifier.cpp
    ${FREAC_SRC_DIR}/engine/worker.cpp
    ${FREAC_SRC_DIR}/engine/worker_singlefile.cpp

    # Headless job queue & workers
    ${FREAC_SRC_DIR}/jobs/job.cpp
    ${FREAC_SRC_DIR}/jobs/jobmanager.cpp
    ${FREAC_SRC_DIR}/jobs/engine/convert.cpp
    ${FREAC_SRC_DIR}/jobs/joblist/addfiles.cpp
    ${FREAC_SRC_DIR}/jobs/joblist/addfolders.cpp
    ${FREAC_SRC_DIR}/jobs/joblist/addtracks.cpp
    ${FREAC_SRC_DIR}/jobs/joblist/removeall.cpp
    ${FREAC_SRC_DIR}/jobs/joblist/removedisc.cpp

    # CDDB core (cache/local/remote/batch)
    ${FREAC_SRC_DIR}/cddb/cddb.cpp
    ${FREAC_SRC_DIR}/cddb/cddbbatch.cpp
    ${FREAC_SRC_DIR}/cddb/cddbcache.cpp
    ${FREAC_SRC_DIR}/cddb/cddbinfo.cpp
    ${FREAC_SRC_DIR}/cddb/cddblocal.cpp
    ${FREAC_SRC_DIR}/cddb/cddbremote.cpp

    # Platform support stubs
    ${FREAC_SRC_DIR}/support/autorelease_none.cpp
    ${FREAC_SRC_DIR}/support/notification_none.cpp

    # Android headless decoupling layer
    ${FREAC_ANDROID_CORE_DIR}/host_callbacks.cpp
    ${FREAC_ANDROID_CORE_DIR}/android_joblist.cpp
    ${FREAC_ANDROID_CORE_DIR}/splitter_engine.cpp
    ${FREAC_ANDROID_CORE_DIR}/cddb_service.cpp
    ${FREAC_ANDROID_CORE_DIR}/cpu_topology.cpp
    ${FREAC_ANDROID_CORE_DIR}/freac_android_context.cpp
)

add_library(freac_core STATIC ${FREAC_CORE_SOURCES})

target_include_directories(freac_core
    PUBLIC
        ${FREAC_INCLUDE_DIR}
        ${FREAC_ANDROID_CORE_DIR}
)

# Hot-path sample processing / verification loops stay -O3
set_source_files_properties(
    ${FREAC_SRC_DIR}/engine/decoder.cpp
    ${FREAC_SRC_DIR}/engine/encoder.cpp
    ${FREAC_SRC_DIR}/engine/processor.cpp
    ${FREAC_SRC_DIR}/engine/verifier.cpp
    ${FREAC_SRC_DIR}/engine/worker.cpp
    ${FREAC_SRC_DIR}/engine/worker_singlefile.cpp
    PROPERTIES COMPILE_OPTIONS "-O3;-march=armv8-a+simd"
)

target_link_libraries(freac_core
    PUBLIC
        boca
        smooth_core
)

freac_apply_size_flags(freac_core)
