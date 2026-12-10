# Split compilation & link flag profiles for freac-android (arm64-v8a)
# - Code/Glue/Containers: -Oz, ThinLTO, hidden visibility, function/data sections, no RTTI/exceptions
# - DSP/Codec Hot Loops:  -O3, ARM64 NEON + FP math, ThinLTO, function/data sections

include(CheckCXXCompilerFlag)

function(freac_configure_android_abi_flags)
    if(ANDROID)
        set(FREAC_COMMON_LTO_FLAGS "-flto=thin")

        # Glue / core C & C++ size-optimized flags
        set(FREAC_SIZE_C_FLAGS
            -Oz
            -fvisibility=hidden
            -ffunction-sections
            -fdata-sections
            -fno-unwind-tables
            -fno-asynchronous-unwind-tables
            ${FREAC_COMMON_LTO_FLAGS}
            CACHE INTERNAL ""
        )

        set(FREAC_SIZE_CXX_FLAGS
            -Oz
            -fno-rtti
            -fno-exceptions
            -fvisibility=hidden
            -fvisibility-inlines-hidden
            -ffunction-sections
            -fdata-sections
            -fno-unwind-tables
            -fno-asynchronous-unwind-tables
            ${FREAC_COMMON_LTO_FLAGS}
            CACHE INTERNAL ""
        )

        # Hot-loop DSP / codec flags (ARMv8-A + NEON is mandatory on arm64-v8a)
        set(FREAC_PERF_C_FLAGS
            -O3
            -march=armv8-a+simd
            -fvisibility=hidden
            -ffunction-sections
            -fdata-sections
            ${FREAC_COMMON_LTO_FLAGS}
            CACHE INTERNAL ""
        )

        set(FREAC_PERF_CXX_FLAGS
            -O3
            -march=armv8-a+simd
            -fno-rtti
            -fno-exceptions
            -fvisibility=hidden
            -fvisibility-inlines-hidden
            -ffunction-sections
            -fdata-sections
            ${FREAC_COMMON_LTO_FLAGS}
            CACHE INTERNAL ""
        )

        set(FREAC_SHARED_LINKER_FLAGS
            -flto=thin
            -Wl,--gc-sections
            -Wl,--icf=all
            -Wl,-z,max-page-size=16384
            -Wl,--as-needed
            -Wl,--exclude-libs,ALL
            CACHE INTERNAL ""
        )
    endif()
endfunction()

function(freac_apply_size_flags target_name)
    if(ANDROID)
        target_compile_options(${target_name} PRIVATE
            $<$<COMPILE_LANGUAGE:C>:${FREAC_SIZE_C_FLAGS}>
            $<$<COMPILE_LANGUAGE:CXX>:${FREAC_SIZE_CXX_FLAGS}>
        )
        target_link_options(${target_name} PRIVATE ${FREAC_SHARED_LINKER_FLAGS})
    endif()
endfunction()

function(freac_apply_perf_flags target_name)
    if(ANDROID)
        target_compile_options(${target_name} PRIVATE
            $<$<COMPILE_LANGUAGE:C>:${FREAC_PERF_C_FLAGS}>
            $<$<COMPILE_LANGUAGE:CXX>:${FREAC_PERF_CXX_FLAGS}>
        )
        target_link_options(${target_name} PRIVATE ${FREAC_SHARED_LINKER_FLAGS})
    endif()
endfunction()
