#!/usr/bin/bash
# Compila o .nds e gera o code.bin correspondente (dados do usuario): bash dsi/make_code.sh [--exact-t]
cd "$(dirname "$0")/.."; rm -f dsi/build/cps3-dsi.elf; bash dsi/build.sh > build/dsi.log 2>&1 || { grep -E "error|region|undefined" build/dsi.log | head; exit 1; }
/c/msys64/opt/wonderful/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm dsi/build/cps3-dsi.elf | awk 'NF==3{print $1,$3}' > build/sym.txt
PRF=$(for f in data_local/prf/*/hot.bin; do dirname "$f"; done)
go(){ MINH=${MINH-16} FAST=$1 python tools/recomp.py data_local/dec/prog10.dec data_local/dec/prog20.dec build/sym.txt $2 $3 $PRF; }
# code.bin usa ITCM e NWRAM; codem.bin e a reserva para quando a NWRAM nao estiver disponivel
set -e
rm -f data_local/code.bin data_local/codem.bin; go 0 data_local/codem.bin $1 > build/codem.log 2>&1 & go 1 data_local/code.bin $1; wait; ls data_local/code.bin data_local/codem.bin > /dev/null
