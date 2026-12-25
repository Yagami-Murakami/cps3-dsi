#!/usr/bin/bash
# Folha de contato de varias cenas no emulador de referencia: bash tools/scenes.sh saida.png quadros estado...
cd "$(dirname "$0")/.."; out=$1;n=$2;shift 2;S="$TEMP/cenas$$";mkdir -p $S;k=100
for f in "$@"; do k=$((k+1)); mkdir -p $S/$k; LOAD=$f SKIP=1 ./build/pc_probe.exe data_local/dec data_local/cd $S/$k $((n+1)) $n >$S/$k.txt 2>&1 & done; wait
python - "$S" "$out" <<'Y'
import glob,sys
from PIL import Image
f=sorted(glob.glob(sys.argv[1]+'/*/f*.ppm'));im=Image.new('RGB',(384*4,224*((len(f)+3)//4)))
for i,p in enumerate(f):im.paste(Image.open(p),((i%4)*384,i//4*224))
im.save(sys.argv[2]);print(len(f),'imagens')
Y
