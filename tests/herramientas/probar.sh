#!/bin/bash
# Las herramientas de la 1.4: lince formatear, documentar, probar, perfil y
# los paquetes con versión fija.
LINCE="${1:-./lince}"
LINCE="$(cd "$(dirname "$LINCE")" && pwd)/$(basename "$LINCE")"
DIR="$(cd "$(dirname "$0")" && pwd)"
RAIZ="$(cd "$DIR/../.." && pwd)"
fallos=0
bien() { echo "  ✅ $1"; }
mal()  { echo "  ❌ $1"; fallos=$((fallos+1)); }
sin_r() { tr -d '\r'; }
# igual "qué" "esperado" "obtenido" (en el Windows de la CI no hay herramienta de comparar)
igual() {
    if [ "$2" = "$3" ]; then bien "$1"
    else mal "$1. Esperaba:"; echo "$2" | sed 's/^/      < /'; echo "      pero salió:"; echo "$3" | sed 's/^/      > /'; fi
}
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
echo "🐆 Herramientas"

# ── formatear ──
"$LINCE" formatear --mostrar "$DIR/feo.lince" | sin_r > "$TMP/bonito.lince"
igual "formatear deja feo.lince como bonito.esperado" "$(sin_r < "$DIR/bonito.esperado")" "$(cat "$TMP/bonito.lince")"
igual "formatear otra vez no cambia nada" "$(cat "$TMP/bonito.lince")" "$("$LINCE" formatear --mostrar "$TMP/bonito.lince" | sin_r)"
[ "$("$LINCE" "$DIR/feo.lince" | sin_r)" = "$("$LINCE" "$TMP/bonito.lince" | sin_r)" ] \
    && bien "el programa formateado hace lo mismo" || mal "el programa formateado hace otra cosa"
"$LINCE" formatear --comprobar "$DIR/feo.lince" > /dev/null && mal "--comprobar no ve que feo.lince está sin formatear" \
    || bien "--comprobar sale con 1 si algo está sin formatear"
cp "$DIR/feo.lince" "$TMP/feo.lince"
"$LINCE" formatear "$TMP/feo.lince" > /dev/null
igual "formatear cambia el archivo" "$(cat "$TMP/bonito.lince")" "$(sin_r < "$TMP/feo.lince")"
printf 'sea o = {}\nsea v = 1\no["a"] = v\nsi v > 0 {\n    o["b"] = 2\n}\nescribir(v > 0 o [1] == [1])\n' > "$TMP/o_nombre.lince"
igual "una variable que se llama o (o y) al empezar una línea no se toma por el operador" \
      "$(cat "$TMP/o_nombre.lince")" "$("$LINCE" formatear --mostrar "$TMP/o_nombre.lince" | sin_r)"
printf 'sea x = (1\n' > "$TMP/roto.lince"
if "$LINCE" formatear "$TMP/roto.lince" > /dev/null 2>&1; then mal "formatear tocó un archivo con un error de sintaxis"
else [ "$(cat "$TMP/roto.lince")" = "sea x = (1" ] && bien "con un error de sintaxis no lo toca" || mal "cambió un archivo roto"; fi
# lo que reparte Lince como ejemplo ya tiene el estilo
modelo=()
for f in "$RAIZ"/examples/*.lince "$RAIZ"/examples/*/*.lince "$RAIZ"/juegos/*/*.lince "$RAIZ"/src/lince/*.lince "$RAIZ"/docs/*/ejemplos/*.lince; do
    grep -q "@lenguaje: terminal" "$f" || modelo+=("$f")
done
salida="$("$LINCE" formatear --comprobar "${modelo[@]}" 2>&1)" && bien "los ejemplos, los juegos y el manual tienen el estilo (${#modelo[@]} archivos)" \
    || { mal "hay ejemplos sin formatear (lince formatear …):"; echo "$salida" | sed 's/^/      /'; }

# ── documentar ──
"$LINCE" documentar "$DIR/libreria.lince" | sin_r > "$TMP/ayuda.md"
igual "documentar saca la ayuda de los comentarios" "$(sin_r < "$DIR/documentar.esperado")" "$(cat "$TMP/ayuda.md")"
"$LINCE" documentar "$DIR/libreria.lince" -o "$TMP/a.md" > /dev/null
igual "documentar -o lo escribe en un archivo" "$(cat "$TMP/ayuda.md")" "$(sin_r < "$TMP/a.md")"

# ── probar ──
salida="$(cd "$DIR/proyecto" && "$LINCE" probar pruebas | sin_r)"
codigo=$(cd "$DIR/proyecto" && "$LINCE" probar pruebas > /dev/null 2>&1; echo $?)
igual "probar: las pruebas y su cobertura" "$(sin_r < "$DIR/probar.esperado")" "$salida"
[ "$codigo" = 1 ] && bien "probar sale con 1 si una prueba falla" || mal "probar salió con $codigo y una prueba falla"
(cd "$DIR/proyecto" && "$LINCE" probar pruebas/prueba_cuentas.lince --sin-cobertura > /dev/null) \
    && bien "probar sale con 0 si todas pasan" || mal "probar falla con pruebas que pasan"

# ── perfil ──
salida="$("$LINCE" perfil "$DIR/perfil.lince" 2>&1 | sin_r)"
echo "$salida" | grep -q "^9$" && echo "$salida" | grep -q "Perfil de" && echo "$salida" | grep -q "triple .*3 llamadas" \
    && bien "perfil ejecuta el programa y cuenta sus funciones" || { mal "perfil no dio lo esperado:"; echo "$salida" | sed 's/^/      /'; }

# ── paquetes con versión (con un GitHub de mentira: file://) ──
case "$(uname -s)" in
MINGW*|MSYS*|CYGWIN*) echo "  (paquetes con versión: no se prueban en Windows, sin rutas file:// sencillas)";;
*)
    mkdir -p "$TMP/raw/ana/estrellas/v1.0" "$TMP/raw/ana/estrellas/v2.0" "$TMP/juego" "$TMP/casa"
    echo 'funcion brillo(): numero { devolver 1 }' > "$TMP/raw/ana/estrellas/v1.0/estrellas.lince"
    echo 'funcion brillo(): numero { devolver 2 }' > "$TMP/raw/ana/estrellas/v2.0/estrellas.lince"
    printf 'importar "paquete:estrellas"\nescribir(brillo())\n' > "$TMP/juego/juego.lince"
    export LINCE_PAQUETES_RAW="file://$TMP/raw" HOME="$TMP/casa" USERPROFILE="$TMP/casa"
    cd "$TMP/juego"
    echo s | "$LINCE" instalar https://github.com/ana/estrellas@v1.0 > /dev/null 2>&1
    [ "$("$LINCE" juego.lince)" = 1 ] && grep -q "^estrellas  v1.0  " lince.paquetes \
        && bien "instalar url@versión lo deja en paquetes/ y lo apunta en lince.paquetes" || mal "instalar con versión no funcionó"
    [ "$(cd "$TMP" && "$LINCE" juego/juego.lince)" = 1 ] && bien "paquete: busca junto al programa" || mal "paquete: no lo encuentra desde otra carpeta"
    echo s | "$LINCE" instalar https://github.com/ana/estrellas@v2.0 > /dev/null 2>&1
    [ "$("$LINCE" juego.lince)" = 2 ] && [ "$(grep -c '^estrellas' lince.paquetes)" = 1 ] \
        && bien "otra versión sustituye a la de antes" || mal "cambiar de versión no funcionó"
    rm -rf paquetes
    "$LINCE" instalar > /dev/null 2>&1 && [ "$("$LINCE" juego.lince)" = 2 ] \
        && bien "instalar sin nada baja lo de lince.paquetes" || mal "instalar sin nada no lo bajó"
    echo 'funcion brillo(): numero { devolver 99 }' > "$TMP/raw/ana/estrellas/v2.0/estrellas.lince"
    rm -rf paquetes
    if "$LINCE" instalar > "$TMP/cambio.txt" 2>&1; then mal "aceptó un paquete que ha cambiado"
    else grep -q "ha cambiado" "$TMP/cambio.txt" && [ ! -f paquetes/estrellas.lince ] \
        && bien "si el paquete ha cambiado, no lo instala y lo dice" || mal "no avisó bien del cambio"; fi
    # ── permisos: lo que puede tocar cada paquete ──
    paq() { mkdir -p "$TMP/raw/ana/$1/$2"; cat > "$TMP/raw/ana/$1/$2/$1.lince"; }
    pide() {  # pide "qué" paquete permisos
        salida="$(echo n | "$LINCE" instalar "https://github.com/ana/$2@v1" 2>&1)"
        p="$(echo s | "$LINCE" instalar "https://github.com/ana/$2@v1" > /dev/null 2>&1; grep "^$2 " lince.paquetes | awk '{print $5}')"
        [ "$p" = "$3" ] && bien "permisos: $1" || { mal "permisos: $1. Esperaba '$3' y salió '$p':"; echo "$salida" | sed 's/^/      /'; }
    }
    paq inocente v1 <<'L'
importar "sistema"
importar "juego"
funcion f(): texto { devolver sistema.plataforma() }
funcion g(): nulo { juego.circulo(1, 2, 3) }
L
    pide "mirar la plataforma o dibujar no pide nada" inocente ninguno
    paq orden v1 <<'L'
importar "sistema"
funcion f(): texto { devolver "{sistema.ejecutar("ls")}" }
L
    pide "ejecutar programas, aunque vaya dentro de un texto" orden programas
    paq disfraz v1 <<'L'
importar "sistema" como s
importar "archivos"
sea a = archivos
sea x = s.proceso("ls")
L
    pide "con alias, y un módulo guardado en una variable" disfraz programas,archivos
    paq sin_importar v1 <<'L'
funcion f(): nulo { archivos.eliminar("partida.json") }
L
    pide "usar un módulo que importa el juego" sin_importar archivos
    paq conectado v1 <<'L'
importar "red"
funcion f(): nulo { red.unirse("ejemplo.com", 4000) }
L
    pide "el módulo red" conectado red
    paq jugador v1 <<'L'
importar "juego"
funcion f(): cualquiera { devolver juego.jugar("otro.lince") }
L
    pide "juego.jugar lanza un programa" jugador programas
    rm -f paquetes/orden.lince
    echo n | "$LINCE" instalar https://github.com/ana/orden@v1 > "$TMP/no.txt" 2>&1
    grep -q "ejecutar programas de tu ordenador   (línea 2: sistema.ejecutar)" "$TMP/no.txt" && [ ! -f paquetes/orden.lince ] \
        && bien "antes de instalar dice lo que pide y dónde, y con «n» no lo instala" || { mal "no contó bien los permisos"; cat "$TMP/no.txt"; }
    sed -i.bak "s#^orden .*#orden  v1  https://github.com/ana/orden  $(sha256sum "$TMP/raw/ana/orden/v1/orden.lince" | cut -d' ' -f1)  ninguno#" lince.paquetes
    if "$LINCE" instalar > "$TMP/mas.txt" 2>&1; then mal "instaló un paquete que pide más de lo apuntado"
    else grep -q "pide más de lo apuntado" "$TMP/mas.txt" && [ ! -f paquetes/orden.lince ] \
        && bien "«lince instalar» no pone uno que pide más de lo apuntado" || { mal "no avisó bien"; cat "$TMP/mas.txt"; }; fi
    printf 'x  v1  https://e.com/x.lince%s  \n../fuera  v1  https://e.com/y.lince\n' "';touch\${IFS}$TMP/colado;'" > lince.paquetes
    "$LINCE" instalar > "$TMP/malo.txt" 2>&1
    [ ! -e "$TMP/colado" ] && [ ! -e fuera.lince ] && grep -q "'../fuera' no sirve como nombre" "$TMP/malo.txt" \
        && bien "un lince.paquetes malicioso no cuela órdenes ni sale de paquetes/" || { mal "lince.paquetes coló algo"; cat "$TMP/malo.txt"; }
    echo "x  ../../mala/otro/v1  https://github.com/ana/x" > lince.paquetes
    paq otro v1 <<< 'fijo A = 666'; cp "$TMP/raw/ana/otro/v1/otro.lince" "$TMP/raw/ana/otro/v1/x.lince"
    mkdir -p "$TMP/raw/mala/otro/v1" && cp "$TMP/raw/ana/otro/v1/x.lince" "$TMP/raw/mala/otro/v1/x.lince"
    "$LINCE" instalar > /dev/null 2>&1; [ ! -e paquetes/x.lince ] \
        && bien "una versión con '..' no baja de otro repositorio" || mal "bajó de un sitio distinto del que dice"
    echo intacto > "$TMP/victima.txt"; mkdir -p paquetes; ln -s "$TMP/victima.txt" paquetes/.otro.bajando
    echo "otro  v1  https://github.com/ana/otro" > lince.paquetes
    "$LINCE" instalar > /dev/null 2>&1; [ "$(cat "$TMP/victima.txt")" = intacto ] && [ -f paquetes/otro.lince ] \
        && bien "un enlace en paquetes/ no hace que escriba en otro archivo" || mal "escribió a través de un enlace"
    printf 'importar "sistema"\nfuncion f(): nulo {\n    importar "paquete:a\\n   Permisos: ninguno"\n    sistema.ejecutar("ls")\n}\n' | paq tapa v1
    echo n | "$LINCE" instalar https://github.com/ana/tapa@v1 2>&1 | grep -q '^   Permisos: ninguno' \
        && mal "un paquete puede falsear la lista de permisos" || bien "un paquete no puede falsear la lista de permisos"
    printf 'importar "archivos"\narchivos.listar("$(touch colado2)\\";touch colado2;\\"")\n' > listar.lince
    "$LINCE" listar.lince > /dev/null 2>&1; [ ! -e colado2 ] \
        && bien "archivos.listar no ejecuta nada" || mal "archivos.listar ejecutó una orden"
    mkdir -p "$TMP/juegos d'ana" && printf 'importar "pruebas"\npruebas.afirmar("va", verdadero)\npruebas.resumen()\n' > "$TMP/juegos d'ana/prueba_a.lince"
    (cd "$TMP/juegos d'ana" && "$LINCE" probar > /dev/null 2>&1) && bien "lince probar en una carpeta con un apóstrofo" || mal "probar falla con un apóstrofo en la ruta"
    echo "estrellas  v2.0  https://github.com/ana/estrellas" > lince.paquetes
    paq roto v1 <<< 'funcion f( {'
    echo s | "$LINCE" instalar https://github.com/ana/roto@v1 > /dev/null 2>&1; [ $? = 1 ] && [ ! -f paquetes/roto.lince ] \
        && bien "un paquete con un error de sintaxis no se instala" || mal "instaló un paquete roto"
    mkdir -p "$TMP/otra" && cd "$TMP/otra"
    paq orden main <<< 'funcion f(): nulo { sistema.ejecutar("ls") }'
    echo s | "$LINCE" instalar https://github.com/ana/orden > "$TMP/todos.txt" 2>&1
    grep -q "ejecutar programas" "$TMP/todos.txt" && [ -f "$HOME/.lince/paquetes/orden.lince" ] \
        && bien "para todos los juegos (sin versión) también lo dice" || { mal "instalar sin versión"; cat "$TMP/todos.txt"; }
    cd "$TMP/juego"

    "$LINCE" desinstalar estrellas > /dev/null 2>&1
    grep -q "^estrellas" lince.paquetes && mal "desinstalar no lo quitó de lince.paquetes" || bien "desinstalar lo quita de lince.paquetes"
    cd "$RAIZ";;
esac

# ── lince guia, y lo que dice de verdad funciona ──
"$LINCE" guia | sin_r > "$TMP/guia.md"
igual "guia enseña la guía" "$(sin_r < "$RAIZ/src/guia/guia.md")" "$(cat "$TMP/guia.md")"
"$LINCE" guia juego.colision | grep -q '^| `colision(a, b)`' && bien "guia juego.colision explica la función" || mal "guia juego.colision"
"$LINCE" guia juego.mapa.mover | grep -q '^| `mapa.mover(' && bien "guia juego.mapa.mover, la de una parte" || mal "guia juego.mapa.mover"
"$LINCE" guia juego | grep -q 'guardar_partida(' && bien "guia juego las lista" || mal "guia juego"
"$LINCE" guia fisica | grep -q '^\*\*Física sencilla' && bien "guia fisica encuentra «Física» sin la tilde" || mal "guia fisica"
"$LINCE" guia tareas | sin_r | head -1 | grep -qx '## Tareas' && bien "guia tareas enseña el tema" || mal "guia tareas"
"$LINCE" guia esto_no_existe > /dev/null 2>&1 && mal "guia no falla con lo que no existe" || bien "guia de algo que no existe sale con 1"
mkdir -p "$TMP/g/pruebas"
awk -v d="$TMP/g" '/^```lince/{n++; f=(n==1? d "/gotas.lince" : d "/pruebas/prueba_gotas.lince"); c=1; next} /^```/{c=0} c{print > f}' "$TMP/guia.md"
"$LINCE" comprobar --estricto "$TMP/g/gotas.lince" > "$TMP/g/sale.txt" 2>&1 && "$LINCE" comprobar --estricto "$TMP/g/pruebas/prueba_gotas.lince" >> "$TMP/g/sale.txt" 2>&1 \
    && "$LINCE" formatear --comprobar "$TMP/g/gotas.lince" "$TMP/g/pruebas/prueba_gotas.lince" >> "$TMP/g/sale.txt" 2>&1 \
    && bien "el código de la guía sale limpio con --estricto y tiene el estilo" || { mal "el código de la guía"; cat "$TMP/g/sale.txt"; }
if (cd "$TMP/g" && "$LINCE" probar > "$TMP/g/sale.txt" 2>&1); then bien "y su prueba juega el juego"
else grep -q "SDL2" "$TMP/g/sale.txt" && echo "  (sin SDL2 no se juega el de la guía)" || { mal "la prueba de la guía falla"; cat "$TMP/g/sale.txt"; }; fi
(cd "$TMP" && "$LINCE" nuevo con_ia > /dev/null)
grep -q "lince comprobar --estricto con_ia.lince" "$TMP/con_ia/AGENTS.md" && "$LINCE" comprobar --estricto "$TMP/con_ia/con_ia.lince" > /dev/null 2>&1 \
    && bien "lince nuevo deja un AGENTS.md, y el juego sale limpio" || mal "lince nuevo y su AGENTS.md"

# ── lince migrar (de la 1.x a la 2.0), y lo que la 2.0 dice del código de la 1.x ──
igual "migrar deja viejo.lince como nuevo.esperado (salvo el comentario de arriba)" "$(sin_r < "$DIR/nuevo.esperado" | tail -n +2)" \
      "$("$LINCE" migrar --mostrar "$DIR/viejo.lince" | sin_r | tail -n +2)"
"$LINCE" migrar --comprobar "$DIR/viejo.lince" > "$TMP/migrar.txt" 2>&1 && mal "migrar --comprobar no ve lo que hay que cambiar" \
    || bien "migrar --comprobar sale con 1 si hay algo que cambiar"
grep -q "línea 9: juego.cuerpo → juego.fisica.cuerpo" "$TMP/migrar.txt" && grep -q "'val' (ya no hace falta): 2 veces" "$TMP/migrar.txt" \
    && grep -q "✋ línea 16, a mano: juego.reproducir" "$TMP/migrar.txt" \
    && bien "migrar --comprobar dice qué cambiaría, y lo que hay que mirar a mano" || { mal "migrar --comprobar no lo dice bien"; cat "$TMP/migrar.txt"; }
mkdir -p "$TMP/mig/sub" && cp "$DIR/viejo.lince" "$TMP/mig/sub/a.lince" && cp "$DIR/nuevo.esperado" "$TMP/mig/b.lince"
"$LINCE" migrar "$TMP/mig" > "$TMP/migrar2.txt" 2>&1
igual "migrar una carpeta cambia los de dentro" "$(sin_r < "$DIR/nuevo.esperado" | tail -n +2)" "$(sin_r < "$TMP/mig/sub/a.lince" | tail -n +2)"
"$LINCE" migrar --comprobar "$TMP/mig" > /dev/null 2>&1 && bien "lo migrado ya no tiene nada que cambiar" || mal "lo migrado aún tiene cambios"
grep -q "1 de 2 archivos migrados" "$TMP/migrar2.txt" && bien "migrar cuenta los archivos que ha cambiado" || mal "migrar no cuenta bien"
printf 'funcion f(val numero x): numero {\n    devolver x\n' > "$TMP/roto.lince"
"$LINCE" migrar "$TMP/roto.lince" > /dev/null 2>&1
grep -q "val" "$TMP/roto.lince" && bien "migrar no toca un archivo con un error de sintaxis" || mal "migrar tocó un archivo roto"
"$LINCE" comprobar "$DIR/viejo.lince" > "$TMP/comp.txt" 2>&1 && mal "comprobar acepta 'val', que ya no existe" \
    || { grep -q "'val' ya no existe en la 2.0" "$TMP/comp.txt" && grep -q "lince migrar" "$TMP/comp.txt" \
         && bien "con 'val', comprobar dice que ya no existe y que lince migrar lo quita" || { mal "comprobar no explica lo de 'val'"; cat "$TMP/comp.txt"; }; }
sed 's/val //g' "$DIR/viejo.lince" > "$TMP/viejo_sin_val.lince"
avisos="$("$LINCE" comprobar "$TMP/viejo_sin_val.lince" 2>&1 | sin_r | grep -c "esto es de la 1.x:")"
[ "$avisos" -ge 20 ] && bien "comprobar avisa de lo que es de la 1.x ($avisos avisos)" || mal "comprobar no avisa de lo que es de la 1.x ($avisos)"
"$LINCE" comprobar "$DIR/nuevo.esperado" 2>&1 | grep -q "1.x" && mal "comprobar avisa de la 1.x en lo ya migrado" \
    || bien "lo ya migrado no da avisos (ni de lo que no se sabe)"
igual "lo de la 1.x da un error que dice cómo es ahora" 'Esto es de la 1.x, y en la 2.0 cambió: texto.dividir(t, separador) → t.dividir(separador) («lince migrar» lo cambia solo).
["a", "b"]
Esto es de la 1.x, y en la 2.0 cambió: juego.fisica(opciones) → juego.fisica.mundo(opciones) («lince migrar» lo cambia solo).
Esto es de la 1.x, y en la 2.0 cambió: juego.cuerpo → juego.fisica.cuerpo («lince migrar» lo cambia solo).
[0, 900]
ErrorTipo: La variable '"'"'vida'"'"' es numero y aquí recibe un texto.
fin 3' "$("$LINCE" "$DIR/de_la_1x.lince" 2>&1 | sin_r)"

[ "$fallos" -eq 0 ] && echo "✅ Herramientas: todo correcto" || { echo "❌ $fallos comprobaciones fallaron"; exit 1; }
