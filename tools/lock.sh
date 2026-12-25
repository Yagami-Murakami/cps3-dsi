#!/usr/bin/bash
# Gera tudo e valida: bash tools/lock.sh QUADROS estado.sav...   (um processo por estado)
cd "$(dirname "$0")/.."; export UCDLL="${UCDLL:-$(python -c "import unicorn,os;print(os.path.dirname(unicorn.__file__).replace(os.sep,'/')+'/lib/unicorn.dll')")}"
N=$1;shift; bash dsi/make_code.sh $EX || exit 1
python -m ziglang cc -O2 -fno-sanitize=undefined -w -Isrc/host -Idsi/source -o build/pclock.exe src/pclock.c || exit 1
i=0; for s in "$@"; do i=$((i+1)); d=data_local/v$i; mkdir -p $d/sf3dsi
 [ -s $d/sf3dsi/gfx.bin ] || for f in bios gfx prog; do ln data_local/sd/sf3dsi/$f.bin $d/sf3dsi/$f.bin; done
 [ "$(cat $d/estado 2>/dev/null)" = "$s" ] || { python - "$s" $d/sf3dsi <<'Y'
import sys,re
src=open('tools/make_sd.py').read();i=src.index("s=rd(sav);p=0")
sys.path.insert(0,'tools');import numpy as np
sw=lambda b:np.frombuffer(b,'>u4').astype('<u4').tobytes();rd=lambda p:open(p,'rb').read();sav,out=sys.argv[1:]
exec(src[i:])
Y
 echo "$s" > $d/estado; }
 rm -f $d/sf3dsi/code.bin; cp data_local/code.bin $d/sf3dsi/
 (LOCK=1 timeout ${T:-70} ./build/pclock.exe $d $N dsi/build/cps3-dsi.elf build/sym.txt > build/lock$i.log 2>&1; echo "== $s ($?)"; tail -3 build/lock$i.log) & done; wait
