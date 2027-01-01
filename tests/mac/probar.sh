#!/bin/bash
# 🐆 Lince — en un Mac: 'lince repartir' hace una .app que se abre, con su firma,
# también la que se hace desde otro sistema (sin firmar entera). Con libSDL2.dylib
# junto a lince. Uso: bash tests/mac/probar.sh ./lince
LINCE="$(cd "$(dirname "${1:-./lince}")" && pwd)/$(basename "${1:-./lince}")"
DIR="$(cd "$(dirname "$0")" && pwd)"
RAIZ="$(cd "$DIR/../.." && pwd)"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
cd "$T"
fallos=0
ok()  { echo "  ✅ $1"; }
mal() { echo "  ❌ $1"; fallos=$((fallos+1)); }
jugar() { env -i HOME="$T/casa" PATH="$PATH" LANG=es_ES.UTF-8 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "${@:2}" "$1/Contents/MacOS/juego" 2>&1; }
mkdir casa

# tareas, generadores, un módulo importado dos veces, partidas guardadas y SDL2
cat > ayuda.lince <<'L'
sea cuenta = 0
funcion sumar(): numero {
    cuenta = cuenta + 1
    devolver cuenta
}
L
printf 'importar "./ayuda" como a\nfuncion otra(): numero { devolver a.sumar() }\n' > ayuda2.lince
cat > juego.lince <<'L'
importar "juego"
importar "./ayuda" como a
importar "./ayuda2" como b
generador tres(): numero {
    producir 1
    producir 2
    producir 3
}
sea vueltas = 0
tarea pasea(): nulo {
    para (i = 0; i < 5; i++) {
        vueltas = vueltas + 1
        esperar(0.05)
    }
}
juego.abrir("Mac", 64, 48)
pasea()
mientras juego.abierto() {
    juego.limpiar("#102030")
    juego.presentar()
}
a.sumar()
sea suma = 0
para cada numero n en tres() { suma = suma + n }
juego.guardar_partida("prueba", {"vale": 7})
escribir("vueltas {vueltas} modulo {b.otra()} suma {suma} guardado {juego.cargar_partida("prueba")["vale"]}")
escribir(juego.carpeta_guardado())
L
"$LINCE" repartir juego.lince --nombre "La Prueba Ñ" > salida.txt 2>&1 || { mal "repartir falló"; cat salida.txt; }
A="juego-mac/La Prueba Ñ.app"
codesign --verify --deep --strict "$A" 2> firma.txt && ok "la .app está firmada entera" || { mal "la firma"; cat firma.txt; }
jugar "$A" LINCE_JUEGO_FOTOGRAMAS=60 > j.txt
grep -qx "vueltas 5 modulo 2 suma 6 guardado 7" j.txt && ok "se abre y juega con la SDL2 que lleva dentro" || { mal "no juega"; cat j.txt; }
grep -qx "$T/casa/Library/Application Support/Lince/la-prueba-n" j.txt && ok "guarda donde guardan las apps de Mac" || { mal "dónde guarda"; cat j.txt; }
plutil -lint "$A/Contents/Info.plist" > /dev/null && ok "la ficha (Info.plist)" || mal "la ficha"
if arch -x86_64 /usr/bin/true 2> /dev/null; then
    env HOME="$T/casa" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LINCE_JUEGO_FOTOGRAMAS=60 arch -x86_64 "$A/Contents/MacOS/juego" 2>&1 | \
        grep -qx "vueltas 5 modulo 2 suma 6 guardado 7" && ok "también como en un Mac con Intel" || mal "como en un Mac con Intel"
fi

# el .zip, descomprimido como lo hace quien juega
mkdir z && ditto -x -k juego-mac.zip z && jugar "z/$A" LINCE_JUEGO_FOTOGRAMAS=5 | grep -q "^vueltas" && ok "el .zip se descomprime y juega" || mal "el .zip"

# la que se hace desde Linux o Windows: el mismo lince sin tocar y sin firmar el conjunto
rm -rf z/juego-mac/*.app/Contents/_CodeSignature
cp "$LINCE" "z/$A/Contents/MacOS/juego"
jugar "z/$A" LINCE_JUEGO_FOTOGRAMAS=5 | grep -q "^vueltas" && ok "la hecha desde otro sistema también se abre" || mal "la hecha desde otro sistema"

# un ejemplo con dibujos: la misma imagen dentro y fuera de la .app
cp "$RAIZ/examples/08_plataformas.lince" e.lince
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LINCE_JUEGO_FOTOGRAMAS=40 LINCE_JUEGO_CAPTURA="$T/uno.bmp" LINCE_JUEGO_SEMILLA=3 LINCE_JUEGO_GUARDADO="$T/g" "$LINCE" e.lince > /dev/null 2>&1
"$LINCE" repartir e.lince > /dev/null 2>&1
jugar e-mac/e.app LINCE_JUEGO_FOTOGRAMAS=40 LINCE_JUEGO_CAPTURA="$T/dos.bmp" LINCE_JUEGO_SEMILLA=3 LINCE_JUEGO_GUARDADO="$T/g2" > /dev/null
[ -s uno.bmp ] && cmp -s uno.bmp dos.bmp && ok "un ejemplo dibuja lo mismo en la .app" || mal "un ejemplo en la .app"

[ $fallos = 0 ] && echo "✅ Mac: todo bien" || { echo "❌ Mac: $fallos fallos"; exit 1; }
