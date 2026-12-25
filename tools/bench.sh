#!/usr/bin/bash
# Mede cenas no melonDS (3 por vez, 300 quadros): bash tools/bench.sh estado...
cd "$(dirname "$0")/.."; i=0
[ -f dsi/build/cps3-dsi.elf ] || { echo "sem binario novo"; exit 1; }
for s in "$@"; do i=$((i+1)); bash dsi/test.sh $i $s ${NQ:-300} ${CAP:-100} ${TT:-50} > build/t$i.log 2>&1 & [ $((i%3)) = 0 ] && wait; done; wait
for k in $(seq 1 $i); do echo "== ${!k} $(tail -1 build/t$k.log)"; python tools/dsireport.py data_local/emu$k/res data_local/dsi$k.png | grep -E "${ROWS:-cpu_us|snd|dma_us|sd_us|build|upload|submit|work|quads|reads|drop|FPS|exib|tiles}"; done
