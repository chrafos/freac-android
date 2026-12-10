#!/usr/bin/env bash
# Cross-compile third-party audio codecs & optional pack libraries for Android arm64-v8a.
# Targets: minSdk 26 (aarch64-linux-android26), NDK r27 LLVM, NEON (-O3 -march=armv8-a+simd),
#          16 KB ELF page alignment (-Wl,-z,max-page-size=16384), unversioned lib<name>.so.
#
# Usage:
#   ./build_codecs_arm64.sh [base|packs|cd|all]
# Env overrides:
#   ANDROID_NDK_HOME  (default: /c/Users/mocri/Downloads/App/android-ndk-r27)
#   JOBS              (default: nproc)
#   STAGE_APK_JNI_DIR (optional: copy base codecs to android/app/src/main/jniLibs/arm64-v8a)

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_ROOT="${SCRIPT_DIR}/src"
BUILD_ROOT="${SCRIPT_DIR}/build/arm64-v8a"
PREFIX="${SCRIPT_DIR}/prebuilt/arm64-v8a"
PACK_STAGE="${SCRIPT_DIR}/packs/arm64-v8a"

ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-/c/Users/mocri/Downloads/App/android-ndk-r27}"
API=26
ABI="arm64-v8a"
HOST_TRIPLE="aarch64-linux-android"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 8)}"
MODE="${1:-base}"

if [[ -d "${ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/linux-x86_64" ]]; then
    TOOLCHAIN="${ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/linux-x86_64"
elif [[ -d "${ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/windows-x86_64" ]]; then
    TOOLCHAIN="${ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/windows-x86_64"
else
    echo "ERROR: NDK LLVM toolchain not found under ${ANDROID_NDK_HOME}" >&2
    exit 1
fi

export CC="${TOOLCHAIN}/bin/${HOST_TRIPLE}${API}-clang"
export CXX="${TOOLCHAIN}/bin/${HOST_TRIPLE}${API}-clang++"
export AR="${TOOLCHAIN}/bin/llvm-ar"
export RANLIB="${TOOLCHAIN}/bin/llvm-ranlib"
export STRIP="${TOOLCHAIN}/bin/llvm-strip"
export NM="${TOOLCHAIN}/bin/llvm-nm"

export CFLAGS="-O3 -march=armv8-a+simd -fPIC -D_FILE_OFFSET_BITS=64 -I${PREFIX}/include"
export CXXFLAGS="-O3 -march=armv8-a+simd -fPIC -D_FILE_OFFSET_BITS=64 -I${PREFIX}/include"
export LDFLAGS="-Wl,-z,max-page-size=16384 -Wl,--gc-sections -L${PREFIX}/lib"
export PKG_CONFIG_PATH="${PREFIX}/lib/pkgconfig"
export PKG_CONFIG_LIBDIR="${PREFIX}/lib/pkgconfig"

mkdir -p "${SRC_ROOT}" "${BUILD_ROOT}" "${PREFIX}/lib" "${PREFIX}/include"

fetch_extract() {
    local name="$1" url="$2" archive="$3"
    local dir="${SRC_ROOT}/${name}"
    if [[ -d "${dir}" ]]; then return 0; fi
    echo "==> Fetching ${name}..."
    local tmp="${BUILD_ROOT}/${archive}"
    curl -fsSL -L "${url}" -o "${tmp}"
    mkdir -p "${dir}"
    tar -xf "${tmp}" -C "${dir}" --strip-components=1
    rm -f "${tmp}"
}

cmake_build() {
    local name="$1" src="$2"
    shift 2
    local bdir="${BUILD_ROOT}/${name}"
    cmake -S "${src}" -B "${bdir}" \
        -DCMAKE_TOOLCHAIN_FILE="${ANDROID_NDK_HOME}/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="${ABI}" \
        -DANDROID_PLATFORM="android-${API}" \
        -DANDROID_STL=c++_static \
        -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="${PREFIX}" \
        -DCMAKE_FIND_ROOT_PATH="${PREFIX}" \
        -DBUILD_SHARED_LIBS=ON \
        -DCMAKE_C_FLAGS="-O3 -march=armv8-a+simd" \
        -DCMAKE_CXX_FLAGS="-O3 -march=armv8-a+simd" \
        -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384 -Wl,--gc-sections" \
        "$@"
    cmake --build "${bdir}" -j "${JOBS}"
    cmake --install "${bdir}"
}

autotools_build() {
    local name="$1" src="$2"
    shift 2
    local bdir="${BUILD_ROOT}/${name}"
    mkdir -p "${bdir}"
    pushd "${bdir}" >/dev/null
    "${src}/configure" \
        --host="${HOST_TRIPLE}" \
        --prefix="${PREFIX}" \
        --enable-shared \
        --disable-static \
        --with-pic \
        "$@"
    make -j "${JOBS}"
    make install
    popd >/dev/null
}

normalize_soname() {
    local libdir="${1:-${PREFIX}/lib}"
    # Android APK packaging requires unversioned lib*.so without symlinks
    find "${libdir}" -maxdepth 1 -type l -name "lib*.so*" | while read -r link; do
        local target
        target="$(readlink -f "${link}")"
        if [[ -f "${target}" && "${link}" =~ \.so$ ]]; then
            rm -f "${link}"
            cp "${target}" "${link}"
        fi
    done
    rm -f "${libdir}"/*.so.* "${libdir}"/*.la
}

build_base() {
    # 1. libogg 1.3.5
    fetch_extract ogg "https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz" "libogg-1.3.5.tar.xz"
    cmake_build ogg "${SRC_ROOT}/ogg" -DBUILD_TESTING=OFF -DINSTALL_DOCS=OFF

    # 2. libvorbis + libvorbisenc 1.3.7
    fetch_extract vorbis "https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz" "libvorbis-1.3.7.tar.xz"
    cmake_build vorbis "${SRC_ROOT}/vorbis"

    # 3. libFLAC 1.4.3
    fetch_extract flac "https://downloads.xiph.org/releases/flac/flac-1.4.3.tar.xz" "flac-1.4.3.tar.xz"
    cmake_build flac "${SRC_ROOT}/flac" -DBUILD_CXXLIBS=OFF -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_UTILS=OFF -DWITH_OGG=ON

    # 4. libopus 1.5.2 (ARM64 NEON + dotprod)
    fetch_extract opus "https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz" "opus-1.5.2.tar.gz"
    cmake_build opus "${SRC_ROOT}/opus" -DOPUS_BUILD_SHARED_LIBRARY=ON -DOPUS_BUILD_PROGRAMS=OFF -DOPUS_BUILD_TESTING=OFF

    # 5. mpg123 1.32.9 (NEON64 assembly decoder)
    fetch_extract mpg123 "https://downloads.sourceforge.net/project/mpg123/mpg123/1.32.9/mpg123-1.32.9.tar.bz2" "mpg123-1.32.9.tar.bz2"
    cmake_build mpg123 "${SRC_ROOT}/mpg123/ports/cmake" -DBUILD_LIBOUT123=OFF

    # 6. LAME 3.100 (libmp3lame.so)
    fetch_extract lame "https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz" "lame-3.100.tar.gz"
    autotools_build lame "${SRC_ROOT}/lame" --disable-frontend --disable-gtktest --enable-nasm=no

    # 7. fdk-aac 2.0.3 (libfdk-aac.so)
    fetch_extract fdk-aac "https://github.com/mstorsjo/fdk-aac/archive/refs/tags/v2.0.3.tar.gz" "fdk-aac-2.0.3.tar.gz"
    cmake_build fdk-aac "${SRC_ROOT}/fdk-aac" -DBUILD_PROGRAMS=OFF

    # 8. libmp4v2 2.1.3 (libmp4v2.so)
    fetch_extract mp4v2 "https://github.com/enzo1982/mp4v2/releases/download/v2.1.3/mp4v2-2.1.3.tar.bz2" "mp4v2-2.1.3.tar.bz2"
    cmake_build mp4v2 "${SRC_ROOT}/mp4v2" -DBUILD_UTILS=OFF

    # 9. libsamplerate 0.2.2 (libsamplerate.so)
    fetch_extract samplerate "https://github.com/libsndfile/libsamplerate/releases/download/0.2.2/libsamplerate-0.2.2.tar.xz" "libsamplerate-0.2.2.tar.xz"
    cmake_build samplerate "${SRC_ROOT}/samplerate" -DLIBSAMPLERATE_EXAMPLES=OFF

    # 10. libsndfile 1.2.2 (libsndfile.so)
    fetch_extract sndfile "https://github.com/libsndfile/libsndfile/releases/download/1.2.2/libsndfile-1.2.2.tar.xz" "libsndfile-1.2.2.tar.xz"
    cmake_build sndfile "${SRC_ROOT}/sndfile" -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_REGTEST=OFF

    # 11. rubberband 4.0.0 (librubberband.so)
    fetch_extract rubberband "https://breakfastquay.com/files/releases/rubberband-4.0.0.tar.bz2" "rubberband-4.0.0.tar.bz2"
    if command -v meson >/dev/null 2>&1; then
        local rb_cross="${BUILD_ROOT}/rubberband-cross.ini"
        cat > "${rb_cross}" <<EOF
[binaries]
c = '${CC}'
cpp = '${CXX}'
ar = '${AR}'
strip = '${STRIP}'
pkg-config = 'pkg-config'
[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'
EOF
        meson setup "${BUILD_ROOT}/rubberband" "${SRC_ROOT}/rubberband" \
            --cross-file="${rb_cross}" \
            --prefix="${PREFIX}" \
            --default-library=shared \
            -Dfft=builtin -Dresampler=libsamplerate -Djni=disabled -Dcmdline=disabled -Dvamp=disabled -Dladspa=disabled -Dlv2=disabled
        ninja -C "${BUILD_ROOT}/rubberband" -j "${JOBS}"
        ninja -C "${BUILD_ROOT}/rubberband" install
    fi

    normalize_soname "${PREFIX}/lib"
    "${STRIP}" --strip-unneeded "${PREFIX}"/lib/lib*.so || true
}

build_packs() {
    mkdir -p "${PACK_STAGE}/ai-denoise/codecs" "${PACK_STAGE}/extra-codecs/codecs"

    # AI Denoise: RNNoise
    fetch_extract rnnoise "https://gitlab.xiph.org/xiph/rnnoise/-/archive/v0.2/rnnoise-v0.2.tar.gz" "rnnoise-0.2.tar.gz"
    if [[ -f "${SRC_ROOT}/rnnoise/autogen.sh" && ! -f "${SRC_ROOT}/rnnoise/configure" ]]; then
        (cd "${SRC_ROOT}/rnnoise" && ./autogen.sh)
    fi
    autotools_build rnnoise "${SRC_ROOT}/rnnoise" --disable-examples --disable-doc
    cp -f "${PREFIX}/lib/librnnoise.so" "${PACK_STAGE}/ai-denoise/codecs/" || true

    # Extra Codecs: Speex 1.2.1
    fetch_extract speex "https://downloads.xiph.org/releases/speex/speex-1.2.1.tar.gz" "speex-1.2.1.tar.gz"
    autotools_build speex "${SRC_ROOT}/speex" --disable-binaries
    cp -f "${PREFIX}/lib/libspeex.so" "${PACK_STAGE}/extra-codecs/codecs/" || true

    # Extra Codecs: Monkey's Audio (MAC) & Bonk (if sources placed in android/third_party/src/{mac,bonk})
    if [[ -f "${SRC_ROOT}/mac/CMakeLists.txt" ]]; then
        cmake_build mac "${SRC_ROOT}/mac" -DBUILD_SHARED=ON
        cp -f "${PREFIX}/lib/libMAC.so" "${PACK_STAGE}/extra-codecs/codecs/" || true
    fi
    if [[ -f "${SRC_ROOT}/bonk/CMakeLists.txt" ]]; then
        cmake_build bonk "${SRC_ROOT}/bonk"
        cp -f "${PREFIX}/lib/libbonk.so" "${PACK_STAGE}/extra-codecs/codecs/" || true
    fi

    normalize_soname "${PREFIX}/lib"
    "${STRIP}" --strip-unneeded "${PACK_STAGE}"/*/*/*.so || true
}

build_cd() {
    mkdir -p "${PACK_STAGE}/cd-ripper/codecs"
    fetch_extract libcdio "https://ftp.gnu.org/gnu/libcdio/libcdio-2.1.0.tar.bz2" "libcdio-2.1.0.tar.bz2"
    autotools_build libcdio "${SRC_ROOT}/libcdio" --without-cd-drive --without-cd-info --without-cdda-player --without-iso-info --without-iso-read

    fetch_extract libcdio-paranoia "https://ftp.gnu.org/gnu/libcdio/libcdio-paranoia-10.2+2.0.2.tar.bz2" "libcdio-paranoia.tar.bz2"
    autotools_build libcdio-paranoia "${SRC_ROOT}/libcdio-paranoia" --disable-example-progs

    normalize_soname "${PREFIX}/lib"
    cp -f "${PREFIX}"/lib/libcdio*.so "${PACK_STAGE}/cd-ripper/codecs/" || true
    "${STRIP}" --strip-unneeded "${PACK_STAGE}/cd-ripper/codecs"/*.so || true
}

case "${MODE}" in
    base)  build_base ;;
    packs) build_packs ;;
    cd)    build_cd ;;
    all)   build_base; build_packs; build_cd ;;
    *)     echo "Usage: $0 [base|packs|cd|all]" >&2; exit 2 ;;
esac

echo "Done (${MODE}). Prebuilt libs in ${PREFIX}/lib"
