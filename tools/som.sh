#!/usr/bin/bash
# Compara o som de referencia (chip CPS-3) com o modelo dos canais do DS: bash tools/som.sh quadros vaga...   (vagas criadas por tools/lock.sh)
cd "$(dirname "$0")/.."; N=$1;shift; python -m ziglang cc -O2 -fno-sanitize=undefined -w -Isrc/host -Idsi/source -o build/pclock.exe src/pclock.c 2>&1 | grep -A3 error && exit 1
mkdir -p data_local/som; for v in "$@"; do (cat data_local/v$v/estado; WAV=data_local/som/v$v timeout 50 ./build/pclock.exe data_local/v$v $N 2>&1 | grep -E "^som|ERRO"; python tools/sndcmp.py data_local/som/v${v}_ref.wav data_local/som/v${v}_ds.wav) > build/som$v.txt & done; wait; for v in "$@"; do cat build/som$v.txt; done
