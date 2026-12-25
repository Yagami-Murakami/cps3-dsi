#!/usr/bin/bash
# Roda o .nds no melonDS (modo DSi) em copia isolada: bash dsi/test.sh VAGA ESTADO.sav QUADROS CAPTURA SEGUNDOS
P="$(cd "$(dirname "$0")/.." && pwd -W)"; S="$P/data_local/emu$1"; [ "$2" = bios ] || [ -s "$2" ] || { echo "estado inexistente: $2"; rm -rf "$S/res"; mkdir -p "$S/res"; exit 1; }
if [ ! -d "$S/emu" ]; then mkdir -p "$S/emu" "$S/sd/sf3dsi"; : "${MELONDS:?aponte MELONDS para a pasta do melonDS ja configurado em modo DSi}"; cp "$MELONDS/"{melonDS.exe,melonDS.toml} "$S/emu/"
 python - "$S/emu/melonDS.toml" "$S" <<'Y'
import sys,re
p,s=sys.argv[1:];t=open(p,encoding='utf-8').read()
i=t.index('[DSi.SD]');a,b=t[:i],t[i:]
b=re.sub(r'FolderPath = .*','FolderPath = "%s/sd"'%s,b,count=1);b=re.sub(r'ImagePath = .*','ImagePath = "%s/sd.bin"'%s,b,count=1);t=a+b
t=re.sub(r'RecentROM = \[.*?\]','RecentROM = []',t,flags=re.S);open(p,'w',encoding='utf-8').write(t)
Y
fi
if [ "$2" = bios ]; then rm -f "$S/sd/sf3dsi/state.bin"; cp "$P/data_local/sd/sf3dsi/cd.bin" "$S/sd/sf3dsi/"; else python "$P/tools/make_sd.py" "$P/data_local/dec" "$P/data_local/cd" "$2" "$S/sd/sf3dsi"; fi; rm -f "$S/sd/sf3dsi/roteiro.txt"; [ -n "$ROT" ] && cp "$P/$ROT" "$S/sd/sf3dsi/roteiro.txt"; cp "${CODE:-$P/data_local/code.bin}" "$S/sd/sf3dsi/code.bin"; rm -f "$S"/sd.bin* "$S"/sd/sf3dsi/{cap*,ss*.bin,log.csv,hash.txt,som.bin,longo.bin,fim.txt,erro.txt}; echo "$3 $4 ${CHK:-0}" > "$S/sd/sf3dsi/quadros.txt"; cp "${NDS:-$P/dsi/cps3-dsi.nds}" "$S/sd/cps3-dsi.nds"
cd "$S/emu"; timeout "$5" ./melonDS.exe "$S/sd/cps3-dsi.nds" > out.txt 2> err.txt & E=$!
# encerra assim que o resultado existir (ou no limite de tempo)
mkdir -p "$S/chk"; rm -f "$S"/chk/*; while kill -0 $E 2>/dev/null; do sleep 2; python "$P/tools/sdget.py" "$S/sd.bin" "$S/chk" fim erro 2>/dev/null; if ls "$S"/chk/*.txt >/dev/null 2>&1; then sleep 1; kill $E; break; fi; done; wait $E 2>/dev/null
rm -rf "$S/res"; mkdir -p "$S/res"; python "$P/tools/sdget.py" "$S/sd.bin" "$S/res" cap ss pan log hash som longo fim erro; ls "$S/res"; cat "$S"/res/{fim,erro}.txt 2>/dev/null
