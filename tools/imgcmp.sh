#!/usr/bin/bash
# Compara as capturas (3D e texto) do .nds atual com as de uma versao anterior: bash tools/imgcmp.sh VERSAO_DIR code_antigo.bin QUADROS CAP estado...
cd "$(dirname "$0")/.."; W="$(pwd -W)"; V=$1;C=$2;N=$3;K=$4;shift 4; i=0
for s in "$@"; do i=$((i+1)); bash dsi/test.sh $i $s $N $K 85 >build/t$i.log 2>&1 & NDS="$W/$V/cps3-dsi.nds" CODE="$W/$C" bash dsi/test.sh $((i+3)) $s $N $K 85 >build/t$((i+3)).log 2>&1 & done; wait
i=0; for s in "$@"; do i=$((i+1)); n=0;t=0;D=""; for f in data_local/emu$i/res/{cap,ss}*; do t=$((t+1)); cmp -s $f data_local/emu$((i+3))/res/$(basename $f) && n=$((n+1)) || D="$D $(basename $f)"; done; echo "$s: $(tail -n1 build/t$i.log) / $(tail -n1 build/t$((i+3)).log) | capturas iguais $n/$t$D"; done
