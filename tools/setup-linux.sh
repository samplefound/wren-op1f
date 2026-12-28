#!/bin/bash
# Sets up everything that building and checking the pack needs, in a folder of its own, on 64-bit Linux:
#     tools/setup-linux.sh ~/op1f-work
# About ten minutes on two cores. It downloads source code from GitHub and compiles it. It fetches no firmware and no
# built packs, and it looks for no unit.
#
# Needs git, gcc, g++, make, bison, flex, and the headers of gmp, mpfr and mpc (libgmp-dev, libmpfr-dev, libmpc-dev on
# Debian and Ubuntu). HOSTLIBS=folder names a folder with include/ and lib/ to use for those three instead.
#
# On an Apple silicon Mac, open-xy's tools/gcc/build-macos.sh builds the compiler. Nobody has run that for this project.
set -euo pipefail
mkdir -p "${1:?give a folder to work in}"; W="$(cd "$1" && pwd)"; J="$(getconf _NPROCESSORS_ONLN)"
at() {  # at FOLDER REPO COMMIT: exactly that commit
    [ -d "$W/$1/.git" ] || git init -q "$W/$1"
    git -C "$W/$1" cat-file -e "$3^{commit}" 2>/dev/null || git -C "$W/$1" fetch -q --depth 1 "https://github.com/$2.git" "$3"
    git -C "$W/$1" checkout -q "$3"
}
echo "== source"
at open-field LaP0573/open-field f48a45de6170eb35a0a2bc0e57413b5c25065ba5
at open-xy etcetc000/open-xy 87794526be0cb18f8de28b8b303408a2c9d74066
at gnu deanm1278/blackfin-plus-gnu e4408a15b9be6cd911283f103a1a3f69e9a6b8c0
at found-os samplefound/found-os 9d62838e96ddd15a437a9d62c48721d44bc2d626
G="$W/gnu"; T="$W/toolchain"; mkdir -p "$T" "$W/build"; export PATH="$T/bin:$PATH"

echo "== patches"
for p in "$W"/open-xy/tools/gcc/patches/0001-*.patch "$W"/open-xy/tools/gcc/patches/macos/0003-*.patch; do
    git -C "$G" apply --ignore-whitespace -R --check "$p" 2>/dev/null || git -C "$G" apply --ignore-whitespace "$p"
done
sed -i 's/{ "SIGSTKSZ", SIGSTKSZ,/{ "SIGSTKSZ", 8192,/' "$G/binutils-gdb/sim/bfin/linux-targ-map.h"     # no longer a constant in glibc
find "$G/binutils-gdb" "$G/gcc" -type f \( -name '*.sh' -o -name install-sh -o -name mkinstalldirs -o -name move-if-change -o -name missing -o -name ylwrap -o -name depcomp -o -name genmultilib -o -name configure -o -name 'config.*' \) -exec chmod +x {} +

quiet() { "$@" > "$W/build/last.log" 2>&1 || { tail -30 "$W/build/last.log"; echo "stopped: $*"; exit 1; }; }
OFF="--target=bfin-elf --prefix=$T --disable-werror --disable-nls --without-zlib"
if [ ! -x "$T/bin/bfin-elf-ld" ]; then
    echo "== assembler and linker"; mkdir -p "$W/build/binutils"; cd "$W/build/binutils"
    quiet "$G/binutils-gdb/configure" $OFF --disable-gdb --disable-sim --disable-gprof --disable-gold --without-zstd CFLAGS="-O2 -std=gnu11 -fcommon" CXXFLAGS=-O2 MAKEINFO=true
    quiet make -j"$J" all-binutils all-gas all-ld MAKEINFO=true
    for d in binutils gas ld; do quiet make -C "$d" install-exec MAKEINFO=true; done
fi
if [ ! -x "$T/bin/bfin-elf-g++" ]; then
    echo "== compiler"; mkdir -p "$W/build/gcc"; cd "$W/build/gcc"
    LIBS=""; [ -z "${HOSTLIBS:-}" ] || LIBS="--with-gmp=$HOSTLIBS --with-mpfr=$HOSTLIBS --with-mpc=$HOSTLIBS"
    quiet "$G/gcc/configure" $OFF $LIBS --enable-languages=c,c++ --without-headers --with-newlib --disable-shared --disable-threads --disable-libssp --disable-libquadmath --disable-libgomp --disable-libatomic --disable-multilib --disable-lto --without-isl --disable-plugin --disable-bootstrap CC=gcc CXX=g++ CFLAGS="-O1 -std=gnu11" CXXFLAGS="-O1 -std=gnu++14 -Wno-narrowing" MAKEINFO=true
    make -j"$J" all-gcc MAKEINFO=true > "$W/build/last.log" 2>&1 || { cp gcc/tm.texi "$G/gcc/gcc/doc/tm.texi"; quiet make -j"$J" all-gcc MAKEINFO=true; }  # the patch changes a page of its manual
    quiet make install-gcc MAKEINFO=true
fi
if [ ! -x "$W/build/sim/sim/bfin/run" ]; then
    echo "== simulator"; mkdir -p "$W/build/sim"; cd "$W/build/sim"
    quiet "$G/binutils-gdb/configure" $OFF --disable-gdb --disable-gas --disable-ld --disable-binutils --disable-gprof --enable-sim CFLAGS="-O2 -std=gnu11 -fcommon -w" MAKEINFO=true
    quiet make -j"$J" all-sim MAKEINFO=true
fi
ln -sfn "$W/build/sim/sim/bfin/run" "$W/simulator"

echo "== open-field's builder"
mkdir -p "$W/open-field/open-xy/local"; cp -R "$W/open-xy/tooling" "$W/open-xy/profiles" "$W/open-field/open-xy/"; ln -sfn "$T" "$W/open-field/open-xy/local/toolchain"
echo "ready. Next:
    render/versions.sh $W/found-os
    wren/build.sh $W/open-field
    wren/test.sh $W/open-field $W/toolchain $W/simulator"
