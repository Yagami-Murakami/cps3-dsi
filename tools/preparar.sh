#!/usr/bin/bash
# Prepara e compila tudo a partir dos arquivos do proprio usuario: bash tools/preparar.sh jogo.chd bios.u2
# Resultado: data_local/sd (copiar o conteudo para a raiz do cartao). Nada de data_local/ pode ser distribuido.
set -e
[ $# = 2 ] || { echo "uso: $0 jogo.chd bios.u2"; exit 1; }
CHD=$(realpath "$1"); BIOS=$(realpath "$2"); cd "$(dirname "$0")/.."; D=data_local; mkdir -p build $D/{cd,dec,rot,prf,sd/sf3dsi}
cp roteiros/*.txt $D/rot/
echo "1/6 extraindo o CD"; python tools/chd_extract.py "$CHD" $D/cd
echo "2/6 decifrando o programa"; python tools/decrypt.py "$BIOS" $D/cd $D/dec
echo "3/6 medindo o codigo mais usado (${ROTS:-todos os roteiros})"
python -m ziglang cc -O2 -fno-sanitize=undefined -w -Isrc -o build/pc_probe.exe src/pc_probe.c
n=0; for r in ${ROTS:-p1 p2 p3 q11 q12 q13 q14 q15 q16 q17 q18}; do mkdir -p $D/prf/$r
 SCRIPT=$D/rot/$r.txt SKIP=1 NOSS=1 ./build/pc_probe.exe $D/dec $D/cd $D/prf/$r ${QUADROS:-9000} 0 1 2>/dev/null & n=$((n+1)); [ $((n%3)) = 0 ] && wait; done; wait
echo "4/6 compilando o .nds e o codigo recompilado"; bash dsi/make_code.sh | tail -1
echo "5/6 retratos do painel"; bash tools/rostos.sh
echo "6/6 pasta do cartao"; python tools/make_sd.py $D/dec $D/cd bios $D/sd/sf3dsi
cp dsi/cps3-dsi.nds $D/sd/; cp $D/{code,codem,rostos}.bin $D/sd/sf3dsi/
echo "pronto: $D/sd"
