#!/bin/sh
set -eu
cd "$(dirname "$0")"
A="${VIOLET_RESOURCES:-/Applications/Violet Agent.app/Contents/Resources}"
T="$A/toolchain"
SYS="$T/sysroot/aarch64-unknown-linux-musl"
L="$SYS/lib"
"$T/bin/clang" --target=aarch64-linux-musl --sysroot="$SYS" -isystem "$SYS/include" -O3 -ffp-contract=fast -fPIE -Wall -Wextra -Werror -static-pie -nostdlib -fuse-ld=lld -Wl,-z,text,-z,relro,-z,now,-s "$L/rcrt1.o" "$L/crti.o" "$SYS/relro-seal.o" pluck.c -L"$L" -lc "$T/lib/clang/19/lib/linux/libclang_rt.builtins-aarch64.a" "$L/crtn.o" -o pluck
python3 "$A/violet-runtime/tools/elf_check.py" pluck
python3 - <<'PY'
from pathlib import Path
b=Path('manifest.txt').read_bytes()
assert b==b'caps: audio-out\n'
with open('pluck','ab') as out:out.write(b+len(b).to_bytes(2,'little')+b'VMF1')
PY
