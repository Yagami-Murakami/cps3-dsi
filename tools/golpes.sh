#!/bin/bash
# Confere no proprio jogo (motor no PC) todos os golpes do painel: cada lutador, cada Super Art. Saida em build/mv/ e resumo na tela.
cd "$(dirname "$0")/.."; mkdir -p build/mv; rm -f build/mv/[0-9]*.txt
python -m ziglang cc -O2 -DVT -fno-sanitize=undefined -w -Isrc/host -Idsi/source -Isrc -o build/pclock_mv.exe src/golpes_teste.c || exit 1
# build/l1 a l3: pastas com sf3dsi/ (bios, cd, code, gfx e prog) sem roteiro.txt
job(){ d=$1;shift; for c in $*; do for sa in 0 1 2; do CH=$c SA=$sa timeout 40 ./build/pclock_mv.exe build/$d 20000 2>/dev/null > build/mv/$c-$sa.txt; done; done; }
job l1 2 1 3 4 5 6 7 & job l2 8 9 10 11 12 13 & job l3 14 16 17 18 19 20 & wait
python tools/golpes.py
