#!/bin/bash
# 🐆 Lince — el módulo steam, sin Steam y con una biblioteca de mentira (falsa.c).
# Uso: bash tests/steam/probar.sh ./lince
LINCE="$(cd "$(dirname "${1:-./lince}")" && pwd)/$(basename "${1:-./lince}")"
DIR="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
cd "$T"
fallos=0
ok()  { echo "  ✅ $1"; }
mal() { echo "  ❌ $1"; fallos=$((fallos+1)); }
igual() { [ "$(tr -d '\r' < "$1")" = "$(tr -d '\r' < "$2")" ]; }      # sin cmp ni diff: en Windows no están
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
cp "$DIR/prueba_steam.lince" . && echo 480 > steam_appid.txt
case "$(uname -s)" in MINGW*|MSYS*) B=steam_api64.dll ;; Darwin) B=libsteam_api.dylib ;; *) B=libsteam_api.so ;; esac

LINCE_JUEGO_GUARDADO="$T/g1" "$LINCE" prueba_steam.lince > no_hay.txt 2>&1
grep -v "^disponible" no_hay.txt > no_hay2.txt
igual no_hay2.txt "$DIR/sin_steam.esperado" && grep -q "^disponible: falso no está la biblioteca" no_hay.txt && ok "sin Steam: todo queda en el aparato" || { mal "sin Steam"; cat no_hay.txt; }

${CC:-gcc} -shared -fPIC -o "$B" "$DIR/falsa.c" || { mal "no compila la biblioteca de mentira"; exit 1; }
LINCE_JUEGO_GUARDADO="$T/g2" "$LINCE" prueba_steam.lince > hay.txt 2>&1
igual hay.txt "$DIR/con_steam.esperado" && ok "con Steam: nombre, logros, estadísticas y marcadores" || { mal "con Steam"; cat hay.txt; }
igual falsa.txt "$DIR/pedido.esperado" && ok "lo que se le pide a Steam" || { mal "lo que se le pide a Steam"; cat falsa.txt; }

# un logro conseguido sin Steam llega a Steam la primera vez que lo hay
mkdir g3 && echo '{"logros": ["SEGUNDO"], "estadisticas": {}, "marcadores": {}}' > g3/steam_sin_steam.json
rm -f falsa.txt
printf 'importar "steam"\nescribir(steam.logros())\n' > otra.lince
LINCE_JUEGO_GUARDADO="$T/g3" "$LINCE" otra.lince > otra.txt 2>&1
grep -qF '["SEGUNDO"]' otra.txt && grep -q "logro SEGUNDO si" falsa.txt && ok "los logros de antes pasan a Steam" || { mal "los logros de antes"; cat otra.txt falsa.txt; }
FALSA_CERRADO=1 LINCE_JUEGO_GUARDADO="$T/g4" "$LINCE" prueba_steam.lince 2>&1 | grep -q "^disponible: falso Cannot create IPC" && ok "con Steam cerrado se juega igual, y dice por qué" || mal "con Steam cerrado"

[ $fallos = 0 ] && echo "✅ Steam: todo bien" || { echo "❌ Steam: $fallos fallos"; exit 1; }
