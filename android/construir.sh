#!/bin/bash
# 🐆 Lince para Android: hace el .apk de un juego.
#
#   android/construir.sh juego.lince [-o juego.apk] [--nombre "Mi juego"]
#                        [--id org.lince.mijuego] [--version 1] [--incluir carpeta]...
#   android/construir.sh --plantilla [-o lince-android.apk]
#
# La plantilla es un .apk de Lince sin juego: con ella, 'lince repartir
# --android juego.lince' hace el .apk sin nada de lo de abajo (ver src/apk.c).
# Lleva también, en aab/, lo que el .aab de Google Play tiene distinto del .apk
# (el manifiesto y los recursos en protobuf, y la configuración del bundle),
# hecho con bundletool: así 'lince repartir --android --aab' hace el .aab.
#
# Necesita, fuera del repositorio (por defecto en ~/lince-android, o donde diga
# LINCE_ANDROID): jdk/ (Java 17), sdk/ (con platforms, build-tools y ndk) y
# SDL2/ (las fuentes de SDL2). Ver android/LEEME.md.
set -e
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
A="${LINCE_ANDROID:-$HOME/lince-android}"
mkdir -p "$A"
# Java y el SDK: los de $A si están; si no, los del sistema (como en la CI)
if [ -d "$A/jdk" ]; then export JAVA_HOME="$A/jdk"; fi
[ -n "$JAVA_HOME" ] && export PATH="$JAVA_HOME/bin:$PATH"
SDK="$A/sdk"
[ -d "$SDK" ] || SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$SDK}}"
NDK="$(ls -d "$SDK"/ndk/* 2>/dev/null | sort -V | tail -1)"
BT="$(ls -d "$SDK"/build-tools/* 2>/dev/null | sort -V | tail -1)"
PLAT="$(ls -d "$SDK"/platforms/android-* 2>/dev/null | sort -V | tail -1)"
SDL="${SDL_RUTA:-$A/SDL2}"
for falta in "$(command -v javac || echo javac)" "$NDK/ndk-build" "$BT/aapt2" "$PLAT/android.jar" "$SDL/Android.mk"; do
    [ -e "$falta" ] || { echo "❌ Falta $falta (ver android/LEEME.md)"; exit 1; }
done

JUEGO="" ; SALIDA="" ; NOMBRE="" ; ID="" ; VERSION=1 ; EXTRAS=() ; PLANTILLA=0
while [ $# -gt 0 ]; do
    case "$1" in
        -o) SALIDA="$2"; shift 2 ;;
        --nombre) NOMBRE="$2"; shift 2 ;;
        --id) ID="$2"; shift 2 ;;
        --version) VERSION="$2"; shift 2 ;;
        --incluir) EXTRAS+=(--incluir "$2"); shift 2 ;;
        --plantilla) PLANTILLA=1; shift ;;
        *) JUEGO="$1"; shift ;;
    esac
done
if [ "$PLANTILLA" = 1 ]; then          # lo que apk.c sabe cambiar
    JUEGO="plantilla"; ID="org.lince.plantilla"; NOMBRE="LINCE_NOMBRE"; SALIDA="${SALIDA:-lince-android.apk}"
    VERSION=1234321                     # la versión que pone 'lince repartir --version'
fi
[ -n "$JUEGO" ] || { echo "Uso: android/construir.sh juego.lince [-o juego.apk] [--nombre \"Mi juego\"] [--id org.lince.mijuego]"; exit 1; }
BASE="$(basename "$JUEGO" .lince)"
SALIDA="${SALIDA:-$BASE.apk}"
NOMBRE="${NOMBRE:-$BASE}"
if [ -z "$ID" ]; then            # 01_pong.lince → org.lince.pong (cada parte empieza por letra)
    PARTE="$(echo "$BASE" | tr -cd 'a-zA-Z0-9' | tr 'A-Z' 'a-z' | sed 's/^[0-9]*//')"
    ID="org.lince.${PARTE:-juego}"
fi
echo "$ID" | grep -Eq '^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)+$' || { echo "❌ El --id es como org.lince.mijuego"; exit 1; }

LINCE="$RAIZ/lince"
make -s -C "$RAIZ" > /dev/null

# 1. Lince y SDL2 para el móvil (se rehacen solo si cambian)
OBRA="$A/obra"
echo "🔧 Compilando Lince y SDL2 para Android..."
"$NDK/ndk-build" -s -j"$(nproc)" NDK_PROJECT_PATH="$OBRA/ndk" NDK_LIBS_OUT="$OBRA/lib" \
    APP_BUILD_SCRIPT="$RAIZ/android/jni/Android.mk" NDK_APPLICATION_MK="$RAIZ/android/jni/Application.mk" \
    SDL_RUTA="$SDL" > "$OBRA.log" 2>&1 || { tail -30 "$OBRA.log"; echo "❌ Falló la compilación para Android"; exit 1; }

# 2. La parte en Java: la de SDL y la actividad de Lince (se rehace si cambia)
if [ ! -f "$OBRA/dex/classes.dex" ] || [ -n "$(find "$RAIZ/android/java" -name '*.java' -newer "$OBRA/dex/classes.dex")" ]; then
    echo "🔧 Compilando la parte en Java..."
    rm -rf "$OBRA/clases" "$OBRA/dex"; mkdir -p "$OBRA/clases" "$OBRA/dex"
    javac -nowarn --release 8 -classpath "$PLAT/android.jar" -d "$OBRA/clases" \
        $(find "$SDL/android-project/app/src/main/java" "$RAIZ/android/java" -name '*.java') 2> "$OBRA/javac.log" ||
        { cat "$OBRA/javac.log"; exit 1; }
    "$BT/d8" --min-api 21 --lib "$PLAT/android.jar" --output "$OBRA/dex" $(find "$OBRA/clases" -name '*.class')
fi

# 3. El juego, el icono y el manifiesto
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/assets" "$T/res/drawable"
if [ "$PLANTILLA" = 1 ]; then
    : > "$T/assets/.vacio"              # sin juego: lo pone 'lince repartir --android'
else
    "$LINCE" compilar "$JUEGO" --datos -o "$T/assets/juego.paq" "${EXTRAS[@]}" > "$T/compilar.log" || { cat "$T/compilar.log"; exit 1; }
fi
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$LINCE" "$RAIZ/android/icono.lince" "$T/res/drawable/icono.png" > /dev/null
NOMBRE_XML="$(printf '%s' "$NOMBRE" | sed 's/&/\&amp;/g; s/</\&lt;/g; s/"/\&quot;/g')"
# el manifiesto, con los permisos que se digan (uno por argumento)
manifiesto() {
    local salida="$1" permisos="" p
    shift
    for p in "$@"; do permisos="$permisos<uses-permission android:name=\"android.permission.$p\" />"; done
    sed -e "s|@ID@|$ID|g" -e "s|@VERSION@|$VERSION|g" -e "s|@NOMBRE@|$NOMBRE_XML|g" \
        -e "s|<!-- @PERMISOS@.*-->|$permisos|" "$RAIZ/android/AndroidManifest.xml" > "$salida"
}
# un juego hecho aquí lleva el permiso de la red si llama a sistema.conexion()
PERMISOS=()
[ "$PLANTILLA" = 0 ] && grep -Eq '\.conexion(_medida)?\(' "$JUEGO" && PERMISOS+=(ACCESS_NETWORK_STATE)
[ "$PLANTILLA" = 0 ] && grep -Eq '^ *importar "red"' "$JUEGO" && PERMISOS+=(ACCESS_NETWORK_STATE INTERNET)
manifiesto "$T/AndroidManifest.xml" "${PERMISOS[@]}"

# 4. El .apk: recursos, código, bibliotecas, alinear y firmar
"$BT/aapt2" compile --dir "$T/res" -o "$T/res.zip"
"$BT/aapt2" link -o "$T/base.apk" -I "$PLAT/android.jar" --manifest "$T/AndroidManifest.xml" \
    -A "$T/assets" "$T/res.zip"
cp "$OBRA/dex/classes.dex" "$T/"
mkdir -p "$T/lib"
cp -r "$OBRA/lib/"* "$T/lib/"
(cd "$T" && zip -q -r base.apk classes.dex lib)

# 5. Para el .aab: el mismo módulo en protobuf y bundletool, que lo convierte en
#    un .aab. De ese .aab, a aab/ de la plantilla va lo que no está ya en el .apk
if [ "$PLANTILLA" = 1 ]; then
    BUNDLETOOL="${BUNDLETOOL:-$A/descargas/bundletool.jar}"
    if [ ! -f "$BUNDLETOOL" ]; then
        mkdir -p "$(dirname "$BUNDLETOOL")"
        curl -sSL -o "$BUNDLETOOL" https://github.com/google/bundletool/releases/download/1.18.1/bundletool-all-1.18.1.jar
    fi
    "$BT/aapt2" link --proto-format -o "$T/proto.apk" -I "$PLAT/android.jar" --manifest "$T/AndroidManifest.xml" \
        -A "$T/assets" "$T/res.zip"
    mkdir -p "$T/modulo/manifest" "$T/modulo/dex" "$T/aab"
    (cd "$T/modulo" && unzip -q ../proto.apk && mv AndroidManifest.xml manifest/ && cp ../classes.dex dex/ && cp -r ../lib . \
        && zip -q -r ../modulo.zip .)
    java -jar "$BUNDLETOOL" build-bundle --modules="$T/modulo.zip" --output="$T/plantilla.aab"
    (cd "$T/aab" && unzip -q ../plantilla.aab -x 'base/dex/*' 'base/lib/*' 'base/res/*' 'base/assets/*' 2> /dev/null)
    (cd "$T" && zip -q -r base.apk aab)

    # La variante «red» (los juegos que llaman a sistema.conexion()): solo
    # cambia el manifiesto, el del .apk y el del .aab (ver elegir_variante en src/apk.c)
    # y la «internet» (los que importan el módulo red): lo mismo con un permiso más.
    for v in red internet; do
        V="$T/variantes/$v"
        mkdir -p "$V/aab/base/manifest" "$T/$v"
        if [ "$v" = red ]; then manifiesto "$T/$v/AndroidManifest.xml" ACCESS_NETWORK_STATE
        else manifiesto "$T/$v/AndroidManifest.xml" ACCESS_NETWORK_STATE INTERNET; fi
        "$BT/aapt2" link -o "$T/$v/red.apk" -I "$PLAT/android.jar" --manifest "$T/$v/AndroidManifest.xml" "$T/res.zip"
        "$BT/aapt2" link --proto-format -o "$T/$v/proto.apk" -I "$PLAT/android.jar" --manifest "$T/$v/AndroidManifest.xml" "$T/res.zip"
        (cd "$V" && unzip -q -o "$T/$v/red.apk" AndroidManifest.xml)
        (cd "$T/$v" && unzip -q -o proto.apk AndroidManifest.xml && mv AndroidManifest.xml "$V/aab/base/manifest/")
    done

    # Las variantes con bibliotecas de Google (anuncios, compras o las dos):
    # las hace Gradle (android/servicios), que trae las bibliotecas y une los
    # manifiestos, y de lo que hace se queda con el manifiesto, los recursos y
    # el código, del .apk y del .aab. Las bibliotecas .so son las de siempre.
    GRADLE_V=8.14.3
    GRADLE="$A/gradle-$GRADLE_V/bin/gradle"
    if [ ! -x "$GRADLE" ]; then
        mkdir -p "$A/descargas"
        curl -sSL -o "$A/descargas/gradle-$GRADLE_V.zip" "https://services.gradle.org/distributions/gradle-$GRADLE_V-bin.zip"
        unzip -q -o "$A/descargas/gradle-$GRADLE_V.zip" -d "$A"
    fi
    # el manifiesto de siempre, sin lo que en Gradle va en build.gradle
    manifiesto "$T/gradle.xml"
    sed -i -e 's|package="[^"]*"||' -e 's|android:versionCode="[^"]*"||' -e 's|android:versionName="[^"]*"||' \
        -e '/<uses-sdk/d' "$T/gradle.xml"
    echo "🔧 Las variantes con anuncios y compras (Gradle)..."
    LINCE_MANIFIESTO="$T/gradle.xml" LINCE_RES="$T/res" LINCE_SDL="$SDL" LINCE_OBRA="$OBRA/servicios" ANDROID_HOME="$SDK" \
        "$GRADLE" -q --no-daemon -p "$RAIZ/android/servicios" --project-cache-dir "$OBRA/gradle-cache" \
        assembleAnunciosRelease assembleComprasRelease assembleAmbosRelease \
        bundleAnunciosRelease bundleComprasRelease bundleAmbosRelease > "$OBRA/gradle.log" 2>&1 ||
        { tail -40 "$OBRA/gradle.log"; echo "❌ Falló Gradle (las variantes con anuncios y compras)"; exit 1; }
    for par in anuncios:anuncios compras:compras ambos:anuncios_compras; do
        sabor="${par%%:*}"; V="$T/variantes/${par#*:}"
        APK_V="$(find "$OBRA/servicios/outputs/apk/$sabor/release" -name '*.apk' | head -1)"
        AAB_V="$(find "$OBRA/servicios/outputs/bundle/${sabor}Release" -name '*.aab' | head -1)"
        [ -f "$APK_V" ] && [ -f "$AAB_V" ] || { echo "❌ Gradle no hizo la variante $sabor"; exit 1; }
        rm -rf "$V" "$T/v"; mkdir -p "$V/aab/base" "$T/v"
        (cd "$V" && unzip -q -o "$APK_V" AndroidManifest.xml resources.arsc 'classes*.dex' 'res/*')
        (cd "$T/v" && unzip -q -o "$AAB_V" 'base/manifest/*' base/resources.pb 'base/res/*' && cp -r base/manifest base/resources.pb base/res "$V/aab/base/")
    done
    (cd "$T" && zip -q -r base.apk variantes)
fi
"$BT/zipalign" -f -p 4 "$T/base.apk" "$T/alineado.apk"
LLAVE="$A/lince-pruebas.keystore"           # una llave de pruebas, solo de esta máquina
[ -f "$LLAVE" ] || keytool -genkeypair -keystore "$LLAVE" -alias lince -keyalg RSA -keysize 2048 \
    -validity 10000 -storepass lince-pruebas -keypass lince-pruebas -dname "CN=Lince pruebas" > /dev/null 2>&1
"$BT/apksigner" sign --ks "$LLAVE" --ks-pass pass:lince-pruebas --key-pass pass:lince-pruebas \
    --out "$SALIDA" "$T/alineado.apk"
rm -f "$SALIDA.idsig"
echo "✅ $SALIDA ($(du -h "$SALIDA" | cut -f1)) — $NOMBRE, $ID"
