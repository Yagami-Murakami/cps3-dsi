#!/bin/bash
# Tira os rostos dos lutadores da tela de selecao, a partir dos arquivos do proprio usuario, para o painel de toque.
# Saida: data_local/rostos.bin (dado do jogo: fica so no cartao do usuario, nunca no .nds nem nas versoes distribuidas)
cd "$(dirname "$0")/.."; mkdir -p build/rosto2
python -m ziglang cc -O2 -fno-sanitize=undefined -w -Isrc -o build/pc_rosto.exe src/pc_probe.c || exit 1
ROSTO=1050 SCRIPT=data_local/rot/q11.txt SKIP=1 ./build/pc_rosto.exe data_local/dec data_local/cd build/rosto2 1051 1050 2>/dev/null | grep "^R " > build/rosto2/r.txt
python tools/rostos.py build/rosto2/r.txt data_local/rostos.bin
