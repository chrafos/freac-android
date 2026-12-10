# Agent Instructions — freac-android

## Tool routing (MANDATORY, not optional)

Violating this is a process bug. If you catch yourself about to use `bash` for a
read, search, or batch command, stop and use the correct tool below.

### 1. Code and symbols: `jcodemunch` FIRST

Order of operations for ANY question about this repo's code:

1. `resolve_repo` (once per session, path = repo root)
2. `index_folder` with `allow_state_change=true`, `incremental=true` if the index
   reports `stale_files`. It has a 30 s MCP timeout — if it times out, do not
   retry in a loop; fall back to `fastsh rg` and note the stale index.
3. Then, in preference order:
   - `get_ranked_context` — "how does X work" questions, one call, answers directly
   - `get_file_outline` — structure of a file before editing it
   - `search_symbols` — find a declaration
   - `get_symbol_source` — read exactly one symbol
   - `check_references` — before changing a signature
   - `register_edit` — after editing

Never `rg`/`findstr`/`fd` a source file before `jcodemunch` has been tried.
`read` is only for verifying exact target lines immediately before an edit.

### 2. Shell, search, batches: `fastsh`

- `run` — single command (`rg`, `fd`, `sed`, `diff`, `git`, `gradle`, `cmake`)
- `run_batch` — multiple independent commands in one call
- `session` — stateful multi-step sequences
- Never put `mcp` inside a batch.

Use `bash` (cmd.exe) only when a command genuinely needs it: single Windows
CLIs such as `adb`, `ffmpeg`, `cargo`, `jcode`.

### 3. Specialist MCPs (connect on demand)

`mcp action=connect server=<name>` before use:

- `browser` — DOM/UI verification
- `context7` — library documentation
- `jcode-extras` — memory, sessions, todos

## Session start

Read, if present: `.agents/conversations/agent_session_state.md`, `AGENTS.md`,
`ACTIVE_MEMORY.md`. Connect `jcode-extras` when continuing prior work.

## Build

- Windows host. No WSL, ever.
- JDK 21 at `C:\Users\mocri\Downloads\App\jdk21\jdk-21.0.13.1+2`
  (JDK 25 breaks Gradle 8.11.1 with `25.0.5.1`).
- Gradle: `C:\Users\mocri\Downloads\App\gradle-home\wrapper\dists\gradle-8.11.1-bin\bpt9gzteqjrbo1mjrsomdt32c\gradle-8.11.1\bin\gradle.bat`
- Build command:

```
C:\Users\mocri\Downloads\App\gradle-home\wrapper\dists\gradle-8.11.1-bin\bpt9gzteqjrbo1mjrsomdt32c\gradle-8.11.1\bin\gradle.bat -p android -Dorg.gradle.java.home=C:\Users\mocri\Downloads\App\jdk21\jdk-21.0.13.1+2 assembleDebug --console=plain
```

- Codec prebuilts are staged into `android/app/src/main/jniLibs/arm64-v8a/`
  from `android/third_party/prebuilt/arm64-v8a/lib/`. Gradle `jniLibs.srcDirs`
  does not merge CMake output and prebuilt codecs; the copy is required.
- Skip `cargo check`/`test`/`build` gates unless asked.

## Repo conventions

- Target `arm64-v8a` only, `minSdk 26`, `targetSdk 34`, 16 KB page aligned.
- Push only to `chrafos/freac-android` (`origin`). Never upstream `enzo1982/*`.
- `smooth_core` is a SHARED library so `freac_jni`, `boca-1.0`, and dynamic
  `.so` plugins share one singleton.
- Android API 26 has no bionic `iconv`; use the bundled GNU libiconv
  (`smooth/include/support/libiconv/libiconv`), never the NDK `iconv.h`.
- SAF input uses `fd://<num>/<displayName>`. The display name is required for
  extension-based decoder probing in `Registry::CreateDecoderForStream`.
  `DriverFD::OpenFILE` handles both pipes and regular files; do not reopen via
  `/proc/self/fd`, it fails for pipes.
