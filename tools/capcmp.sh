#!/usr/bin/bash
# Saida real do mixer do DSi emulado x referencia do chip (vozes 1 e 3 mudas nos dois lados: seus temporizadores servem a captura): bash tools/capcmp.sh estado...
cd "$(dirname "$0")/.."; i=0; mkdir -p data_local/som
for s in "$@"; do i=$((i+1)); (CHK=2 bash dsi/test.sh $i $s 540 0 55 > build/t$i.log 2>&1; RFPS=59.8261 SMASK=fff5 WAV=data_local/som/c$i ./build/pclock.exe data_local/emu$i/sd 540 >/dev/null 2>&1
 python - $i <<'Y'
import sys,wave
k=sys.argv[1];d=open('data_local/emu%s/res/som.bin'%k,'rb').read();import numpy as np
a=np.frombuffer(d,'<i2');w=wave.open('data_local/som/c%s_dsi.wav'%k,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(32768);w.writeframes(np.repeat(a,2).tobytes());print('capturados %.1f s'%(len(a)/32768))
Y
 python tools/sndcmp.py data_local/som/c${i}_ref.wav data_local/som/c${i}_dsi.wav janela) > build/cap$i.txt 2>&1 & done; wait; for k in $(seq 1 $i); do echo "== ${!k}: $(tail -1 build/t$k.log)"; tail -4 build/cap$k.txt; done
