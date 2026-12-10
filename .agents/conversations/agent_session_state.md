# Agent Session State — `freac-android`

Last updated: 2026-12-11 (Asia/Bangkok, +07:00)  
Branch: `master`  
Status: **Phase 2 code complete (awaiting build/verification gate); ready for Phase 3 (BoCA hybrid static/plugin Registry, base codecs + AAudio, companion plugin packs)**  
Agent memory IDs (`jcode-extras`):
- `mem_1796927021272_991437071` (initial full architecture plan)
- `mem_1796927235692_625510751` (updated plan with locked user decisions)
- `mem_1796927378381_452059975` (detailed smooth/boca audit)

## Host Environment Verified
- Android NDK: `C:\Users\mocri\Downloads\App\android-ndk-r27` (`aarch64-linux-android21+` clang/clang++)
- Android SDK: `C:\Users\mocri\Downloads\App\android-sdk` (`platforms/android-34`, `build-tools/34.0.0`, `platform-tools/adb.exe`)
- JDK: `jdk25` (`JAVA_HOME`) + `jdk21` installed
- Build tools: `cmake`, `ninja`, `clang` available
- Submodules initialized:
  - `smooth` -> `v0.9.10-95-gfe1d58c8` (`fe1d58c8`)
  - `boca` -> `v1.0.7-96-g2e43aa44` (`2e43aa44`)

## Phase 1 Artifacts Implemented (No Build Run Yet)
- `smooth/include/smooth/io/drivers/driver_fd.h` + `smooth/classes/io/drivers/driver_fd.cpp`: `DriverFD` for `fd://<num>` SAF `ParcelFileDescriptor` URIs (`F_DUPFD_CLOEXEC`, `read`/`write`/`lseek64`/`ftruncate`/`fsync`/`fstat`).
- Hooked `fd://` into `smooth/classes/io/instream.cpp`, `outstream.cpp`, `smooth/classes/files/file.cpp`, `smooth/classes/io/drivers/Makefile`, `smooth/Makefile`.
- Android headless patches in `smooth`:
  - `threadposix.h`/`cpp`: `#ifndef __ANDROID__ pthread_cancel` + `cancelled` flag.
  - `directory.cpp`: `opendir`/`readdir`/`fnmatch` fallback for `__ANDROID_API__ < 28`.
  - `dynamicloader.cpp`: skip `<gtk/gtk.h>` and `/etc/ld.so.conf`, use `dladdr` on smooth symbol.
  - `system.h`/`cpp` + `application.h`: Android directory override setters (`SetApplicationDataDirectory`, `SetApplicationCacheDirectory`, `SetResourcesDirectory`, `SetTempDirectory`, `SetStartupDirectory`, `SetApplicationDirectory`).
  - `cpu.cpp`: bypass bundled `libcpuid` sysfs/MSR probe on Android, use `sysconf(_SC_NPROCESSORS_ONLN)`.
  - `http.cpp`: guard `<curl/curl.h>` on Android unless `SMOOTH_USE_CURL`.
  - `string.cpp`: guard `iconvctl` behind `defined(ICONV_SET_TRANSLITERATE)`.
  - `definitions.unix.h`: hide `SMOOTHAPI` when `SMOOTH_STATIC` is defined.
  - `bitmapheadless.h`/`cpp` + `bitmapbackend.cpp` + `mutexbackend.cpp`/`semaphorebackend.cpp`/`threadbackend.cpp`/`timerbackend.cpp`: in-memory headless bitmap + `SMOOTH_STATIC` backend retention.
  - `smooth/classes/gui/headless_stubs.cpp` + `smooth/misc/init.cpp`: headless `Widget`, `Application`, `Application::Lock`, and `QuickMessage` stubs.
- Android CMake / NDK r27 build files:
  - `android/cmake/android-arm64.toolchain.cmake` (`arm64-v8a`, `android-26`, `c++_static`, `ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON`).
  - `android/cmake/OptimizationFlags.cmake` (split `-Oz` ThinLTO/ICF/hidden vs `-O3 -march=armv8-a+simd`, `-Wl,-z,max-page-size=16384`).
  - `android/cmake/SmoothCore.cmake` (`smooth_core` + bundled `zlib`, `libbz2`, `libiconv`, `libxml2`, `libjpeg`, `libpng`, `libwebp`).
  - `android/patches/smooth-android-headless.patch`: updated to also include `Layer`, `Entry`, and `ListEntry` headless stubs in `smooth/classes/gui/headless_stubs.cpp`.
- `android/patches/boca-android-core.patch`: Android updates for `boca/runtime/common/utilities.cpp` (logcat + `nativeLibraryDir` discovery), `boca/runtime/application/registry.cpp` (`libboca_<type>_*.so` matching), and `boca/runtime/common/config.cpp` (clean `appData`/`appCache` subdirs).

## Phase 2 Artifacts Implemented (No Build Run Yet)
- `android/core/host_callbacks.h` + `host_callbacks.cpp`: thread-safe `HostCallbacks` bridge for lossy-to-lossless confirmation, single/batch overwrite prompts, single-file format picker, single-output-file picker, messages, job errors/warnings, job status updates, CDDB errors, and CDDB multi-match selection.
- `android/core/android_joblist.h` + `android_joblist.cpp`: GUI-free `AndroidJobList` wired to `BoCA::JobList` signals (`onComponentAddTrack`, `onComponentRemoveTrack`, `onComponentModifyTrack`, `onComponentSelectTrack`, `onComponentMarkTrack`/`UnmarkTrack`, `doAddFiles`, `doRemoveAllTracks`, `getTrackList`), plus mark/select/pattern/playlist operations.
- `android/core/splitter_engine.h` + `splitter_engine.cpp`: GUI-free `SplitterEngine` extracted from `DialogSplitter` supporting Time, Parts, and Metadata split modes, track-boundary vs sample-accurate splitting, repeat-end overlap, preview generation, and `JobConvert` scheduling.
- `android/core/cddb_service.h` + `cddb_service.cpp`: headless `CDDBService` replacing `cddbQueryDlg::QueryCDDB` (cache -> local CDDB -> remote CDDB, auto-select or `HostCallbacks::onCDDBMultiMatch`, submit).
- `android/core/freac_android_context.h` + `freac_android_context.cpp`: `AndroidEngineContext` lifecycle owner configuring smooth/BoCA sandbox paths, initializing `BoCA::Init("fre:ac")`, `AndroidJobList`, and `JobManager`.
- Guarded GUI coupling under `__ANDROID__` in `src/jobs/job.cpp`, `src/jobs/jobmanager.cpp`, `src/jobs/engine/convert.cpp`, `src/jobs/joblist/addfiles.cpp`, `src/jobs/joblist/addtracks.cpp`, `src/engine/converter.cpp`, `src/progress.cpp`, `src/utilities.cpp`, `src/config.cpp`.
- `android/cmake/BocaCore.cmake` (`libboca-1.0.so` shared runtime) and `android/cmake/FreacCore.cmake` (`freac_core` static engine with `-O3 -march=armv8-a+simd` on `engine/*` hot paths and `-Oz` ThinLTO/ICF on glue), wired into root `CMakeLists.txt`.

## Locked User Requirements & Decisions
1. **Target**: Android `arm64-v8a` only (`minSdk 26`, `targetSdk 34`, 16 KB ELF page alignment `-Wl,-z,max-page-size=16384`).
2. **UI Toolkit**: Jetpack Compose (Material 3) with R8 full-mode + resource shrinking.
3. **Distribution**: Sideload / power-user release (NO Play Store).
4. **Storage**: Optional `MANAGE_EXTERNAL_STORAGE` (All Files Access) for direct zero-overhead POSIX path access, recursive folder scans, in-place overwrite, and delete-after-encoding, with SAF `content://` `ParcelFileDescriptor` (`fd://`) fallback.
5. **Modular Downloads (No Play Feature Delivery)**:
   - Base APK stays lean (~9-13 MB): statically links `smooth-core`, `boca-core`, `freac-core`, `AAudio` output, primary native codecs (FLAC, LAME/mpg123 MP3, FDK-AAC/FAAD2/MP4v2, Opus, Ogg Vorbis, WavPack, libsndfile, raw PCM, `meh!`), and core DSPs (`libsamplerate`, `rubberband`, `channels`, `format`, `hdcd`, `volume`, `replaygain`).
   - Separated downloadable modules:
     - **RNNoise Pack**: companion plugin APK (`librnnoise` + `boca_dsp_rnnoise`) + SHA-256-verified neural weights downloaded into `filesDir/modules/rnnoise/`.
     - **Extra/Rare Codecs Pack**: companion plugin APK with audio-only minimal FFmpeg (`--enable-small --disable-everything` + ALAC/WMA/AC3/EAC3/DTS/TAK/Shorten/AMR/TrueHD/MKA) + `exhale` (xHE-AAC) + `mac` + `musepack` + `speex`.
     - **USB OTG CD Ripper Pack**: companion plugin APK with `libcdio` + `libcdio-paranoia` + Android `UsbManager` USB-SCSI bulk-transfer transport + `AccurateRip` extension/verifier.
   - Companion native APKs share signing cert so `BoCA::Registry` legally `dlopen()`s from `applicationInfo.nativeLibraryDir` on Android 10-15 without W^X SELinux violations.
6. **Scope Focus**: Strictly GUI + `ConversionForegroundService` (no `freaccmd` CLI binary in v1).
7. **Zero-Animation / Reduced Motion Accessibility**:
   - App setting: `AnimationMode` (`SYSTEM` / `DISABLED` / `ENABLED`).
   - Root `CompositionLocalProvider` with `LocalAnimationsEnabled`, custom `MotionDurationScale(0f)`, static `LocalIndication` (no animated ripple), `snap()` animation specs, `EnterTransition.None`/`ExitTransition.None` on `NavHost`, and zero-frame transitions across dialogs/sheets/snackbars/progress bars.
8. **Size & Compute Optimization**:
   - Split compiler flags: `-O3 -march=armv8-a+simd` + ARM64 NEON asm for codec/DSP inner loops; `-Oz -fno-rtti -fno-exceptions -fvisibility=hidden -ffunction-sections -fdata-sections -flto=thin` + `-Wl,--gc-sections,--icf=all,--strip-all` for glue/engine/containers.
   - Single monolithic `libfreac_android.so` for base components (hybrid static + verified plugin `BoCA::Registry`).
   - Native NDK `AAudio` output (`boca_output_aaudio`) for playback.
   - ARM64 `big.LITTLE` core detection for default thread count and SuperFast mode.

9. **Plugin Hosting / Download Source**: GitHub Releases manifest URL (configurable in settings, with SHA-256 verification and offline local-file import fallback).
10. **Base vs Downloadable Codec Split (Locked)**:
   - **Base APK**: FLAC, MP3 (LAME/mpg123), AAC/MP4 (FDK-AAC/FAAD2/MP4v2), Opus, Ogg Vorbis, WavPack, WAV/AIFF (`libsndfile`), `RubberBand`, `libsamplerate`, `meh!`.
   - **Downloadable modules**: RNNoise (+ weights), minimal FFmpeg (ALAC/WMA/AC3/DTS/TAK/etc.), Exhale, MAC, Musepack, Speex, USB OTG CD Ripper (`libcdio` + `AccurateRip`).

## Planned Phases
- **Phase 1**: Init `smooth` & `boca` submodules, create headless `smooth` Android CMake target + `fd://` I/O stream driver.
- **Phase 2**: Decouple `freac-core` static lib from `smooth::GUI` (`HostCallbacks` for `JobConvert::Precheck`, headless `AndroidJobList`, headless `SplitterEngine`, structured `BoCA::ConfigLayer` schema).
- **Phase 3**: Hybrid static/plugin `BoCA::Registry`, cross-compile base `arm64-v8a` codecs/DSP + `boca_output_aaudio`, build separated plugin packs (`plugin-rnnoise`, `plugin-extra-codecs`, `plugin-cdrip`), add `big.LITTLE` thread tuning.
- **Phase 4**: Thin JNI bridge (`libfreac_android.so`), `ConversionForegroundService`, storage layer (`MANAGE_EXTERNAL_STORAGE` + SAF), Zero-Animation Compose root, full-parity Compose UI (Joblist, Player, Tag Editor, DSP Chain, Splitter, Settings/Configs, Module Manager, CDDB/USB Ripper, Logs/Errors).
- **Phase 5**: `bloaty`/`apkanalyzer` size audit + real-device `simpleperf` NEON/thermal/battery profiling + parity & zero-animation tests.
