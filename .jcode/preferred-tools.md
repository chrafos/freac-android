# Preferred Tool Routing

Read this before touching any file. The routing below is mandatory.

## 0. Session start

Read `.agents/conversations/agent_session_state.md` (if present), `AGENTS.md`,
and `ACTIVE_MEMORY.md`. Connect `jcode-extras` when continuing prior work.

## 1. Code and symbols: `jcodemunch` MUST come first

Call order for any code question in this repo:

1. `resolve_repo` with `path` = repo root
2. If the index reports `stale_files`, run `index_folder` with
   `allow_state_change=true` and `incremental=true`. The MCP timeout is 30 s;
   if it times out, fall back to `fastsh rg` and say the index is stale. Do not
   retry in a loop.
3. Then pick one:

| Need | Action |
| --- | --- |
| "How does X work" | `get_ranked_context` (one call, add `compress=true` for budget) |
| Structure of a file | `get_file_outline` |
| Find a declaration | `search_symbols` |
| Read one symbol | `get_symbol_source` |
| Impact of a signature change | `check_references` |
| Record an edit | `register_edit` |

`rg`, `findstr`, and `fd` are NOT allowed on repo source files until
`jcodemunch` has been tried. `read` is only for confirming exact lines right
before an edit.

## 2. Shell, search, batches: `fastsh`

- `run` for a single command
- `run_batch` for several independent commands
- `session` for stateful sequences
- `mcp` never goes inside a batch

`bash` (cmd.exe) is only for single Windows CLIs: `adb`, `ffmpeg`, `cargo`,
`jcode`.

## 3. Specialist MCPs, connect on demand

`mcp action=connect server=<name>`:

- `browser` for DOM and UI checks
- `context7` for library docs
- `jcode-extras` for memory, sessions, todos

## 4. Fallbacks

`jcode --tools *` (`gmail`, `calendar`, `swarm`, `jcode_docs`), `fast-anything`,
`rust-anything`, `rea`, skills under `~/.agents/skills*`, built-in `websearch`.

## 5. Build gate

Do not run `cargo check`, `test`, `build`, Gradle, or APK builds unless asked
or required to verify a release or bundle error.
