#!/bin/bash
# Prueba el revisor ('lince comprobar', el mismo que usa el editor): que da los
# avisos que tiene que dar y ninguno de más en programas correctos.
LINCE="${1:-./lince}"
DIR="$(cd "$(dirname "$0")" && pwd)"
RAIZ="$(cd "$DIR/../.." && pwd)"
fallos=0
avisos() { "$LINCE" comprobar "$1" 2>&1 | tr -d '\r' | grep 'Aviso en línea'; }
echo "🐆 Revisor"

salida="$(avisos "$DIR/avisos.lince")"
if [ "$salida" = "$(tr -d '\r' < "$DIR/avisos.esperado")" ]; then
    echo "  ✅ avisa de lo que tiene que avisar ($(echo "$salida" | wc -l) avisos)"
else
    echo "  ❌ los avisos no son los esperados:"
    diff <(tr -d '\r' < "$DIR/avisos.esperado") <(echo "$salida") | sed 's/^/      /'
    fallos=$((fallos+1))
fi

# Programas correctos: ningún aviso (un aviso falso enseña a no hacerles caso)
for f in "$DIR/limpio.lince" "$RAIZ"/examples/*.lince "$RAIZ"/juegos/*/*.lince; do
    [ -f "$f" ] || continue
    salida="$(avisos "$f")"
    if [ -n "$salida" ]; then
        echo "  ❌ avisos falsos en ${f#$RAIZ/}:"; echo "$salida" | sed 's/^/      /'
        fallos=$((fallos+1))
    fi
done
[ "$fallos" -eq 0 ] && echo "  ✅ ningún aviso en limpio.lince, los ejemplos ni los juegos"

# Que no dé por bueno lo que no arranca, --estricto y --json
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
LINCE_ABS="$(cd "$(dirname "$LINCE")" && pwd)/$(basename "$LINCE")"
cd "$TMP"
sale() {   # sale "qué" código "texto que tiene que salir" argumentos...
    que="$1"; esperado="$2"; texto="$3"; shift 3
    salida="$("$LINCE_ABS" comprobar "$@" 2>&1 | tr -d '\r')"
    "$LINCE_ABS" comprobar "$@" > /dev/null 2>&1; codigo=$?
    if [ "$codigo" = "$esperado" ] && echo "$salida" | grep -qF -- "$texto"; then echo "  ✅ $que"
    else echo "  ❌ $que (salió con $codigo):"; echo "$salida" | sed 's/^/      /'; fallos=$((fallos+1)); fi
}
echo 'escribir(1)' > bien.lince
printf 'importar "juego"\njuego.circlo(1, 2, 3)\n' > aviso.lince
printf 'importar "./no_esta"\n' > falta.lince
printf 'importar "./bien.lince"\n' > sobra.lince
printf 'importar "juegos"\n' > modulo.lince
printf 'importar "paquete:no_esta"\n' > paquete.lince
printf 'escribir(1)\nfuncion f( {\n' > roto.lince
printf 'importar "./roto"\n' > medio.lince
printf 'importar "./medio"\nescribir(1)\n' > lejos.lince
printf 'importar "./b"\nfijo A = 1\n' > a.lince
printf 'importar "./a"\nfijo B = 1\n' > b.lince
printf 'funcion f(): nulo {\n    importar "./no_esta"\n}\nf()\n' > dentro.lince
sale "con avisos sale con 0, como siempre" 0 "Sintaxis correcta" aviso.lince
sale "--estricto: con avisos sale con 1" 1 "con --estricto no puede haber ninguno" --estricto aviso.lince
sale "--estricto: sin avisos sale con 0" 0 "Sintaxis correcta" --estricto bien.lince
sale "un archivo importado que no está es un error" 1 "No se encuentra './no_esta.lince'" falta.lince
sale "importar con .lince: dice que sobra" 1 "va sin '.lince'" sobra.lince
sale "un módulo que no existe es un error" 1 "¿Querías decir 'juego'?" modulo.lince
sale "un paquete sin instalar es un error" 1 "'no_esta' no está instalado" paquete.lince
sale "un error de sintaxis en lo que importa lo importado" 1 "Error en línea 2 de roto.lince" lejos.lince
sale "dos archivos que se importan el uno al otro" 0 "Sintaxis correcta" a.lince
sale "un importar roto dentro de una función es un aviso" 0 "Aviso en línea 2: No se encuentra" dentro.lince
sale "--json: un aviso" 0 '"ok": true, "errores": 0, "avisos": 1' --json aviso.lince
sale "--json: un error de sintaxis, con su columna" 1 '"linea": 2, "columna": 12' --json roto.lince
sale "--json: un archivo que no existe" 1 '"ok": false' --json nada.lince
sale "una opción que no existe" 1 "Opción desconocida" --nada bien.lince
if command -v python3 > /dev/null; then
    for f in *.lince; do "$LINCE_ABS" comprobar --json "$f" 2>/dev/null | python3 -c 'import json,sys; json.loads(sys.stdin.buffer.read().decode("utf-8"))' \
        || { echo "  ❌ --json no da JSON con $f"; fallos=$((fallos+1)); }; done
fi
cd "$RAIZ"

[ "$fallos" -eq 0 ] && echo "✅ Revisor: todo correcto" || { echo "❌ $fallos comprobaciones fallaron"; exit 1; }
