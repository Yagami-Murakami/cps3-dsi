#!/usr/bin/bash
# Compila o .nds: bash dsi/build.sh   (usa o BlocksDS do MSYS2)
D="$(cd "$(dirname "$0")" && pwd -W)"
MSYSTEM=MSYS /c/msys64/usr/bin/bash.exe -lc 'export PATH=/opt/wonderful/bin:$PATH BLOCKSDS=/opt/wonderful/thirdparty/blocksds/core WONDERFUL_TOOLCHAIN=/opt/wonderful; cd "$(cygpath -u "$1")" && make -f Makefile.arm7 SOURCEDIRS=arm7 INCLUDEDIRS=source && make -j8 NAME=cps3-dsi GAME_ICON=icone.gif GAME_TITLE="3rd Strike DSi" GAME_SUBTITLE="V0.7" GAME_AUTHOR="uso pessoal" DEFINES="-DNDEBUG $2" SOURCEDIRS=source INCLUDEDIRS=source' _ "$D" "$XDEF" 2>&1
