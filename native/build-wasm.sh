#!/usr/bin/env bash
# Rebuild public/engine/leostreet.wasm from native/src.
# Requires wasi-sdk 25 (https://github.com/WebAssembly/wasi-sdk/releases).
# Point WASI_SDK at the extracted SDK if it is not under ~/wasi.
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
sdk=${WASI_SDK:-"$HOME/wasi/wasi-sdk-25.0-x86_64-linux"}
cxx="$sdk/bin/clang++"
if [[ ! -x "$cxx" ]]; then
  echo "wasi-sdk clang++ not found at $cxx" >&2
  echo "Download wasi-sdk 25 and set WASI_SDK, then run this script again." >&2
  exit 1
fi
mkdir -p "$root/public/engine"
"$cxx" --target=wasm32-wasip1 -std=c++20 -O2 -fno-exceptions -fno-rtti \
  -I "$root/native/include" \
  "$root/native/src/rng.cpp" \
  "$root/native/src/clock.cpp" \
  "$root/native/src/sandbox.cpp" \
  "$root/native/src/story.cpp" \
  -mexec-model=reactor \
  -Wl,--export=ls_rng_next \
  -Wl,--export=ls_story_draw \
  -Wl,--export=ls_sandbox_frame_ms \
  -Wl,--export=ls_resume_catchup_seconds \
  -Wl,--export=ls_fx_sell \
  -Wl,--export=ls_sandbox_preview \
  -Wl,--export=ls_sandbox_preview_focus \
  -Wl,--export=ls_story_step \
  -Wl,--export=ls_story_judge \
  -Wl,--export=malloc \
  -Wl,--export=free \
  -o "$root/public/engine/leostreet.wasm"
echo "wrote $root/public/engine/leostreet.wasm"
