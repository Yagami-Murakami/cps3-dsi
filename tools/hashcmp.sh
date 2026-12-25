#!/usr/bin/bash
# Compara a RAM do jogo quadro a quadro: PC (interpretador) x DSi emulado (ARM recompilado). bash tools/hashcmp.sh estado...
cd "$(dirname "$0")/.."; i=0
for s in "$@"; do i=$((i+1)); (CHK=1 bash dsi/test.sh $i $s 300 100 50 > build/t$i.log 2>&1; HASH=1 ./build/pclock.exe data_local/emu$i/sd 300 2>/dev/null | cut -d' ' -f1,2 | tr -d '\r' > build/h$i.txt; tr -d '\r' < data_local/emu$i/res/hash.txt > build/d$i.txt
 echo "$s: $(tail -1 build/t$i.log) | quadros iguais: $(paste -d' ' build/h$i.txt build/d$i.txt | awk '$1==$3&&$2==$4{n++}END{print n+0"/"NR}')") & [ $((i%3)) = 0 ] && wait; done; wait
