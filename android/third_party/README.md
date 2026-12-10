# Third-Party Codecs (arm64-v8a)

`fre:ac` Android bundles dependency-free codecs directly in `libfreac_jni.so` (`wave`, `aiff`, `au`, `voc`, `alac`, `cuesheet`, `hdcd`, `surround`, `id3v1`, `id3v2`, `apev2`, `riff`, `cart`, `tocplist`, `m3u`, `pls`, `vclt`, `wpl`, `xspf`, `md5`, `aaudio-out`) and loads external codecs at runtime via `BoCA::Utilities::LoadCodecDLL()`.

## Expected Prebuilt Layout
Place compiled `arm64-v8a` libraries (16 KB ELF page aligned, `-O3 -march=armv8-a+simd`, stripped) in:

- `android/third_party/prebuilt/arm64-v8a/lib/`:
  - Core APK codecs (`app/src/main/jniLibs/arm64-v8a/`):
    - `libogg.so`
    - `libFLAC.so`
    - `libmp3lame.so`
    - `libmpg123.so`
    - `libvorbis.so`, `libvorbisenc.so`
    - `libopus.so`
    - `libfdk-aac.so`
    - `libmp4v2.so`
    - `libsamplerate.so`
    - `libsndfile.so`
    - `librubberband.so`
- Optional Downloadable / Local-Import Module Packs (`<appData>/boca/` & `<appData>/boca/codecs/`):
  - `ai-denoise`: `libboca_dsp_rnnoise.so` + `codecs/librnnoise.so`
  - `extra-codecs`: `libboca_{decoder,encoder}_{bonk,mac,speex}.so` + `codecs/{libbonk,libMAC,libspeex}.so`
  - `cd-ripper`: `libboca_{decoder,deviceinfo}_{cdio,cdparanoia}.so`, `libfreac_verifier_accuraterip.so` + `codecs/libcdio*.so`

## Build Options
1. **Cross-compile script** (Linux/WSL/MSYS2 + NDK r27):
   ```bash
   ./android/third_party/build_codecs_arm64.sh base
   ./android/third_party/build_codecs_arm64.sh packs
   ```
2. **CMake FetchContent / Local Mirror** (during Gradle configure):
   Pass `-DFREAC_THIRD_PARTY_BUILD_FROM_SOURCE=ON` (automatically uses `android/third_party/src/<name>` if extracted offline).
