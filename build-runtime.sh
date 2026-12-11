#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
out=${1:-build}
mkdir -p -- "$out"
"${DLLTOOL:-llvm-dlltool}" -m i386 -k -d runtime/kernel.def -l "$out/kernel.a"
extra=()
if [[ "${RE2_DESC_TRACE:-0}" == 1 ]]; then extra+=( -DRE2_DESC_TRACE ); fi
if [[ "${RE2_NATIVE_DDRAW_TEST:-0}" == 1 ]]; then extra+=( -DRE2_NATIVE_DDRAW_TEST ); fi
if [[ "${RE2_SAVE_ROUTE_WITNESS:-0}" == 1 ]]; then extra+=( -DRE2_SAVE_ROUTE_WITNESS ); fi
if [[ "${RE2_RUNTIME_TARGET:-proton}" == windows ]]; then
  if [[ ${#extra[@]} -ne 0 ]]; then
    printf 'Windows candidate cannot include QA switches\n' >&2
    exit 2
  fi
  extra+=( -DRE2_WINDOWS_RELEASE_RUNTIME )
elif [[ "${RE2_RUNTIME_TARGET:-proton}" != proton ]]; then
  printf 'Unknown runtime target\n' >&2
  exit 2
fi
for file in d3d9 qa_item_context save_ui; do
  "${CC:-clang}" --target=i686-w64-windows-gnu -O2 -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -Iruntime "${extra[@]}" -c "runtime/$file.c" -o "$out/$file.o"
done
"${PE_LD:-ld}" -mi386pe --shared --entry 0 --no-insert-timestamp --image-base 0x10000000 -o "$out/d3d9.dll" runtime/proxy.def "$out/d3d9.o" "$out/qa_item_context.o" "$out/save_ui.o" "$out/kernel.a"
