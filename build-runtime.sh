#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
out=${1:-build}
mkdir -p -- "$out"
"${DLLTOOL:-llvm-dlltool}" -m i386 -k -d runtime/kernel.def -l "$out/kernel.a"
for file in d3d9 qa_item_context save_ui; do
  "${CC:-clang}" --target=i686-w64-windows-gnu -O2 -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin -Iruntime -c "runtime/$file.c" -o "$out/$file.o"
done
"${PE_LD:-ld}" -mi386pe --shared --entry 0 --no-insert-timestamp --image-base 0x10000000 -o "$out/d3d9.dll" runtime/proxy.def "$out/d3d9.o" "$out/qa_item_context.o" "$out/save_ui.o" "$out/kernel.a"
