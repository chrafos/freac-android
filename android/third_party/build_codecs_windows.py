#!/usr/bin/env python3
"""
Windows-native (no WSL) ARM64-v8a codec builder for fre:ac Android.
Uses Android NDK r27 + SDK CMake 3.22.1 + Ninja across all CPU cores,
minimizing binary size (hidden visibility where safe, --gc-sections, --icf=all,
-Wl,-z,max-page-size=16384, llvm-strip --strip-unneeded) with -O3 -march=armv8-a+simd.
"""

import argparse
import lzma
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SRC_DIR = ROOT / "src"
BUILD_DIR = ROOT / "build" / "arm64-v8a"
PREFIX = ROOT / "prebuilt" / "arm64-v8a"
LIB_DIR = PREFIX / "lib"
INC_DIR = PREFIX / "include"

NDK = Path(os.environ.get("ANDROID_NDK_HOME", r"C:\Users\mocri\Downloads\App\android-ndk-r27"))
CMAKE_BIN = Path(os.environ.get("CMAKE_BIN", r"C:\Users\mocri\Downloads\App\android-sdk\cmake\3.22.1\bin\cmake.exe"))
NINJA_BIN = Path(os.environ.get("NINJA_BIN", r"C:\Users\mocri\Downloads\App\android-sdk\cmake\3.22.1\bin\ninja.exe"))
TOOLCHAIN_FILE = NDK / "build" / "cmake" / "android.toolchain.cmake"
LLVM_BIN = NDK / "toolchains" / "llvm" / "prebuilt" / "windows-x86_64" / "bin"
STRIP_BIN = LLVM_BIN / "llvm-strip.exe"

JOBS = os.cpu_count() or 12

ARCHIVES = {
    "ogg": ("https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz", "libogg-1.3.5.tar.xz"),
    "vorbis": ("https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz", "libvorbis-1.3.7.tar.xz"),
    "flac": ("https://downloads.xiph.org/releases/flac/flac-1.4.3.tar.xz", "flac-1.4.3.tar.xz"),
    "opus": ("https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz", "opus-1.5.2.tar.gz"),
    "mpg123": ("https://downloads.sourceforge.net/project/mpg123/mpg123/1.32.9/mpg123-1.32.9.tar.bz2", "mpg123-1.32.9.tar.bz2"),
    "lame": ("https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz", "lame-3.100.tar.gz"),
    "fdk-aac": ("https://github.com/mstorsjo/fdk-aac/archive/refs/tags/v2.0.3.tar.gz", "fdk-aac-2.0.3.tar.gz"),
    "mp4v2": ("https://github.com/enzo1982/mp4v2/archive/refs/tags/v2.1.3.tar.gz", "mp4v2-2.1.3.tar.gz"),
    "samplerate": ("https://github.com/libsndfile/libsamplerate/releases/download/0.2.2/libsamplerate-0.2.2.tar.xz", "libsamplerate-0.2.2.tar.xz"),
    "sndfile": ("https://github.com/libsndfile/libsndfile/releases/download/1.2.2/libsndfile-1.2.2.tar.xz", "libsndfile-1.2.2.tar.xz"),
    "rubberband": ("https://breakfastquay.com/files/releases/rubberband-4.0.0.tar.bz2", "rubberband-4.0.0.tar.bz2"),
}


def run(cmd, cwd=None):
    print(f">> {' '.join(str(c) for c in cmd)}", flush=True)
    subprocess.run([str(c) for c in cmd], cwd=cwd, check=True)


def extract_archive(archive_path: Path, dest: Path):
    if dest.exists():
        shutil.rmtree(dest)
    dest.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive_path, mode="r:*") as tf:
        members = tf.getmembers()
        if not members:
            raise RuntimeError(f"Empty archive: {archive_path}")
        for m in members:
            parts = Path(m.name).parts
            if len(parts) <= 1:
                continue
            rel = Path(*parts[1:])
            if rel.is_absolute() or ".." in rel.parts:
                continue
            target = dest / rel
            if m.isdir():
                target.mkdir(parents=True, exist_ok=True)
            elif m.issym() or m.islnk():
                # Skip Windows-hostile symlinks inside test/doc dirs
                continue
            elif m.isfile():
                target.parent.mkdir(parents=True, exist_ok=True)
                with tf.extractfile(m) as src_f, open(target, "wb") as dst_f:
                    shutil.copyfileobj(src_f, dst_f)


def fetch_extract(name: str) -> Path:
    dest = SRC_DIR / name
    if dest.exists() and any(dest.iterdir()):
        return dest
    url, archive_name = ARCHIVES[name]
    archive_path = BUILD_DIR / archive_name
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    if not archive_path.exists():
        print(f"==> Downloading {name} from {url}...", flush=True)
        run(["curl.exe", "-fSL", "-L", url, "-o", archive_path])
    print(f"==> Extracting {archive_name}...", flush=True)
    extract_archive(archive_path, dest)
    return dest


def cmake_build(name: str, src_sub: Path, extra_args=None):
    bdir = BUILD_DIR / name
    if bdir.exists():
        shutil.rmtree(bdir)
    bdir.mkdir(parents=True, exist_ok=True)

    c_flags = f"-O3 -march=armv8-a+simd -ffunction-sections -fdata-sections -D_FILE_OFFSET_BITS=64 -I{INC_DIR.as_posix()}"
    cxx_flags = f"-O3 -march=armv8-a+simd -ffunction-sections -fdata-sections -D_FILE_OFFSET_BITS=64 -I{INC_DIR.as_posix()}"
    ld_flags = f"-Wl,-z,max-page-size=16384 -Wl,--gc-sections -Wl,--icf=all -Wl,--as-needed -L{LIB_DIR.as_posix()}"

    cmd = [
        CMAKE_BIN,
        "-G", "Ninja",
        "-S", src_sub,
        "-B", bdir,
        f"-DCMAKE_MAKE_PROGRAM={NINJA_BIN.as_posix()}",
        f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN_FILE.as_posix()}",
        "-DANDROID_ABI=arm64-v8a",
        "-DANDROID_PLATFORM=android-26",
        "-DANDROID_STL=c++_static",
        "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_INSTALL_PREFIX={PREFIX.as_posix()}",
        f"-DCMAKE_PREFIX_PATH={PREFIX.as_posix()}",
        "-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH",
        "-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH",
        "-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH",
        "-DBUILD_SHARED_LIBS=ON",
        "-DCMAKE_POLICY_DEFAULT_CMP0057=NEW",
        "-DCMAKE_POLICY_DEFAULT_CMP0077=NEW",
        f"-DCMAKE_C_FLAGS={c_flags}",
        f"-DCMAKE_CXX_FLAGS={cxx_flags}",
        f"-DCMAKE_SHARED_LINKER_FLAGS={ld_flags}",
    ]
    if extra_args:
        cmd.extend(extra_args)

    run(cmd)
    run([CMAKE_BIN, "--build", bdir, "-j", str(JOBS)])
    run([CMAKE_BIN, "--install", bdir])


def patch_lame_cmake(src: Path):
    cm = src / "CMakeLists.txt"
    if cm.exists():
        return
    # Minimal libmp3lame.so CMake build (no GTK/frontend/decoder overhead needed beyond symbols BoCA checks)
    cm.write_text(r'''cmake_minimum_required(VERSION 3.16)
project(lame C)

file(GLOB LAME_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/libmp3lame/*.c")
list(FILTER LAME_SOURCES EXCLUDE REGEX ".*(depdgopt|portableio)\\.c$")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/config.h" [=[
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MATH_H 1
#define HAVE_MEMCPY 1
#define STDC_HEADERS 1
#define TIME_WITH_SYS_TIME 1
#define SIZEOF_SHORT 2
#define SIZEOF_INT 4
#define SIZEOF_LONG 8
#define SIZEOF_LONG_LONG 8
#define SIZEOF_FLOAT 4
#define SIZEOF_DOUBLE 8
#define HAVE_IEEE754_FLOAT32_T 1
typedef float ieee754_float32_t;
typedef double ieee754_float64_t;
#define TAKEHIRO_IEEE754_HACK 1
#define USE_FAST_LOG 1
#define HAVE_MPGLIB 1
#define DECODE_ON_THE_FLY 1
]=])

file(GLOB MPG_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mpglib/*.c")

add_library(mp3lame SHARED ${LAME_SOURCES} ${MPG_SOURCES})
target_include_directories(mp3lame PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libmp3lame"
    "${CMAKE_CURRENT_SOURCE_DIR}/mpglib"
)
target_compile_definitions(mp3lame PRIVATE HAVE_CONFIG_H=1)
target_link_libraries(mp3lame PRIVATE m)
install(TARGETS mp3lame LIBRARY DESTINATION lib)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/lame.h" DESTINATION include/lame)
''', encoding="utf-8")


def patch_vorbis_cmake(src: Path):
    # Ensure vorbis CMake finds prebuilt ogg cleanly & skips ancient cmake_minimum_required failure
    cm = src / "CMakeLists.txt"
    txt = cm.read_text(encoding="utf-8")
    if "cmake_minimum_required(VERSION 2." in txt or "cmake_minimum_required(VERSION 3.0" in txt:
        txt = txt.replace("cmake_minimum_required(VERSION 2.8.12)", "cmake_minimum_required(VERSION 3.16)")
        txt = txt.replace("cmake_minimum_required(VERSION 3.0)", "cmake_minimum_required(VERSION 3.16)")
        cm.write_text(txt, encoding="utf-8")
    # Vorbis 1.3.7 uses GNU/clang symbol version script or .def; on Android LLD undefined version symbols fail unless stripped
    for vcm in [src / "lib" / "CMakeLists.txt"]:
        if vcm.exists():
            vtxt = vcm.read_text(encoding="utf-8")
            if "vorbis.def" not in vtxt:
                continue
            # Keep default visibility on vorbis symbols


def patch_fdk_aac_android(src: Path):
    f = src / "libSBRdec" / "src" / "lpp_tran.cpp"
    txt = f.read_text(encoding="utf-8")
    if '#include "log/log.h"' in txt:
        txt = txt.replace('#include "log/log.h"', '#define android_errorWriteLog(x, y) ((void)0)')
        f.write_text(txt, encoding="utf-8")


def patch_mp4v2_cmake(src: Path):
    cm = src / "CMakeLists.txt"
    if cm.exists():
        return
    # Build libmp4v2.so directly from src/ and libplatform/ for Android POSIX
    cm.write_text(r'''cmake_minimum_required(VERSION 3.16)
project(mp4v2 C CXX)
set(CMAKE_CXX_STANDARD 14)

file(GLOB MP4V2_CORE "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB MP4V2_BMFF "${CMAKE_CURRENT_SOURCE_DIR}/src/bmff/*.cpp")
file(GLOB MP4V2_ITMF "${CMAKE_CURRENT_SOURCE_DIR}/src/itmf/*.cpp")
file(GLOB MP4V2_QTDATA "${CMAKE_CURRENT_SOURCE_DIR}/src/qtff/*.cpp")
file(GLOB MP4V2_PLAT
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/io/File.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/io/FileSystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/io/File_posix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/io/FileSystem_posix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/number/random_posix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/process/process_posix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/sys/error.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/time/time.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform/time/time_posix.cpp"
)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/include/mp4v2")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/mp4v2/project.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/mp4v2/project.h"
    @ONLY
)

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libplatform/config.h" [=[
#define HAVE_INTTYPES_H 1
#define HAVE_STDINT_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STDLIB_H 1
#define HAVE_MEMORY_H 1
#define HAVE_DLFCN_H 1
#define STDC_HEADERS 1
#define PACKAGE_BUGREPORT "https://github.com/enzo1982/mp4v2/issues"
#define PACKAGE_NAME "MP4v2"
#define PACKAGE_STRING "MP4v2 2.1.3"
#define PACKAGE_TARNAME "mp4v2"
#define PACKAGE_VERSION "2.1.3"
]=])

add_library(mp4v2 SHARED
    ${MP4V2_CORE}
    ${MP4V2_BMFF}
    ${MP4V2_ITMF}
    ${MP4V2_QTDATA}
    ${MP4V2_PLAT}
)
target_include_directories(mp4v2 PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libplatform"
)
target_compile_definitions(mp4v2 PRIVATE HAVE_CONFIG_H=1 MP4V2_EXPORTS=1)
target_compile_options(mp4v2 PRIVATE -Wno-narrowing -Wno-deprecated-declarations)
install(TARGETS mp4v2 LIBRARY DESTINATION lib)
''', encoding="utf-8")


def patch_rubberband_cmake(src: Path):
    cm = src / "CMakeLists.txt"
    if cm.exists():
        return
    # RubberBand ships single/RubberBandSingle.cpp containing full C+C++ API with builtin FFT
    cm.write_text(r'''cmake_minimum_required(VERSION 3.16)
project(rubberband C CXX)
set(CMAKE_CXX_STANDARD 17)

add_library(rubberband SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/single/RubberBandSingle.cpp"
)
target_include_directories(rubberband PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/rubberband"
)
target_compile_definitions(rubberband PRIVATE
    NO_THREAD_CHECKS=1
    NO_TIMING=1
    USE_BUILTIN_FFT=1
    USE_BQRESAMPLER=1
)
target_link_libraries(rubberband PRIVATE m)
install(TARGETS rubberband LIBRARY DESTINATION lib)
''', encoding="utf-8")


def normalize_and_strip():
    if not LIB_DIR.exists():
        return
    # Remove versioned/static clutter; keep only real unversioned lib*.so
    for item in list(LIB_DIR.iterdir()):
        if item.is_symlink():
            target = item.resolve()
            if item.name.endswith(".so") and target.exists():
                item.unlink()
                shutil.copy2(target, item)
            else:
                item.unlink()
    for item in list(LIB_DIR.iterdir()):
        if ".so." in item.name or item.name.endswith(".a") or item.name.endswith(".la"):
            item.unlink()
    # Keep only libs required by base APK BoCA wrappers (drop unused libsyn123.so / libvorbisfile.so)
    for unused in ("libsyn123.so", "libvorbisfile.so"):
        p = LIB_DIR / unused
        if p.exists():
            p.unlink()
    for so in LIB_DIR.glob("lib*.so"):
        run([STRIP_BIN, "--strip-unneeded", so])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", help="Comma-separated subset of codecs to build")
    args = parser.parse_args()

    LIB_DIR.mkdir(parents=True, exist_ok=True)
    INC_DIR.mkdir(parents=True, exist_ok=True)

    only = set(args.only.split(",")) if args.only else None

    def wanted(name):
        return only is None or name in only

    if wanted("ogg"):
        s = fetch_extract("ogg")
        cmake_build("ogg", s, ["-DBUILD_TESTING=OFF", "-DINSTALL_DOCS=OFF", "-DINSTALL_PKG_CONFIG_MODULE=OFF", "-DINSTALL_CMAKE_PACKAGE_MODULE=OFF"])

    if wanted("vorbis"):
        s = fetch_extract("vorbis")
        patch_vorbis_cmake(s)
        cmake_build("vorbis", s, [
            f"-DOGG_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DOGG_LIBRARY={(LIB_DIR / 'libogg.so').as_posix()}",
        ])

    if wanted("flac"):
        s = fetch_extract("flac")
        cmake_build("flac", s, [
            "-DBUILD_CXXLIBS=OFF",
            "-DBUILD_PROGRAMS=OFF",
            "-DBUILD_EXAMPLES=OFF",
            "-DBUILD_UTILS=OFF",
            "-DBUILD_TESTING=OFF",
            "-DINSTALL_MANPAGES=OFF",
            "-DWITH_OGG=ON",
            f"-DOGG_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DOGG_LIBRARY={(LIB_DIR / 'libogg.so').as_posix()}",
        ])

    if wanted("opus"):
        s = fetch_extract("opus")
        cmake_build("opus", s, [
            "-DOPUS_BUILD_SHARED_LIBRARY=ON",
            "-DOPUS_BUILD_PROGRAMS=OFF",
            "-DOPUS_BUILD_TESTING=OFF",
            "-DOPUS_INSTALL_PKG_CONFIG_MODULE=OFF",
            "-DOPUS_INSTALL_CMAKE_CONFIG_MODULE=OFF",
        ])

    if wanted("mpg123"):
        s = fetch_extract("mpg123")
        cmake_build("mpg123", s / "ports" / "cmake", [
            "-DBUILD_LIBOUT123=OFF",
            "-DNO_SYN123=ON",
            "-DNO_MESSAGES=ON",
            "-DCHECK_MODULES=OFF",
        ])

    if wanted("lame"):
        s = fetch_extract("lame")
        patch_lame_cmake(s)
        cmake_build("lame", s)

    if wanted("fdk-aac"):
        s = fetch_extract("fdk-aac")
        patch_fdk_aac_android(s)
        cmake_build("fdk-aac", s, ["-DBUILD_PROGRAMS=OFF"])

    if wanted("mp4v2"):
        s = fetch_extract("mp4v2")
        patch_mp4v2_cmake(s)
        cmake_build("mp4v2", s)

    if wanted("samplerate"):
        s = fetch_extract("samplerate")
        cmake_build("samplerate", s, [
            "-DLIBSAMPLERATE_EXAMPLES=OFF",
            "-DLIBSAMPLERATE_INSTALL=ON",
            "-DBUILD_TESTING=OFF",
        ])

    if wanted("sndfile"):
        s = fetch_extract("sndfile")
        cmake_build("sndfile", s, [
            "-DBUILD_PROGRAMS=OFF",
            "-DBUILD_EXAMPLES=OFF",
            "-DBUILD_REGTEST=OFF",
            "-DBUILD_TESTING=OFF",
            "-DENABLE_PACKAGE_CONFIG=OFF",
            "-DENABLE_EXTERNAL_LIBS=ON",
            f"-DOGG_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DOGG_LIBRARY={(LIB_DIR / 'libogg.so').as_posix()}",
            f"-DVorbis_Vorbis_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DVorbis_Vorbis_LIBRARY={(LIB_DIR / 'libvorbis.so').as_posix()}",
            f"-DVorbis_Enc_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DVorbis_Enc_LIBRARY={(LIB_DIR / 'libvorbisenc.so').as_posix()}",
            f"-DFLAC_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DFLAC_LIBRARY={(LIB_DIR / 'libFLAC.so').as_posix()}",
            f"-DOPUS_INCLUDE_DIR={(INC_DIR).as_posix()}",
            f"-DOPUS_LIBRARY={(LIB_DIR / 'libopus.so').as_posix()}",
        ])

    if wanted("rubberband"):
        s = fetch_extract("rubberband")
        patch_rubberband_cmake(s)
        cmake_build("rubberband", s)

    normalize_and_strip()
    print("\n=== Built arm64-v8a libraries ===", flush=True)
    total = 0
    for so in sorted(LIB_DIR.glob("lib*.so")):
        sz = so.stat().st_size
        total += sz
        print(f"  {so.name:24s} {sz / 1024:8.1f} KB", flush=True)
    print(f"Total prebuilt codec payload: {total / (1024 * 1024):.2f} MB", flush=True)


if __name__ == "__main__":
    main()
