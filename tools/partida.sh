#!/usr/bin/bash
# Partida inteira no DSi emulado a partir da BIOS, com soma da RAM a cada 32 quadros contra o PC: bash tools/partida.sh QUADROS SEGUNDOS roteiro...
cd "$(dirname "$0")/.."; N=$1;T=$2;shift 2;i=${OFF:-0}
for r in "$@"; do i=$((i+1)); (CHK=${CHK:-1} ROT=$r bash dsi/test.sh $i bios $N ${CAP:-0} $T > build/t$i.log 2>&1
 cp $r data_local/emu$i/sd/sf3dsi/roteiro.txt; HASH=1 ./build/pclock.exe data_local/emu$i/sd $N 2>build/pe$i.txt > build/ph$i.txt
 python tools/longo.py $i > build/pr$i.txt 2>&1) & done; wait; i=${OFF:-0}; for r in "$@"; do i=$((i+1)); echo "== $r: $(tail -1 build/t$i.log)"; cat build/pr$i.txt; done
