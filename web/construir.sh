#!/bin/bash
# 🐆 Lince — compila Lince para el navegador: lince-web/ (lince.js, lince.wasm y
# pagina.html), lo que usa 'lince repartir --para web'. Necesita Emscripten (emcc).
#   web/construir.sh [carpeta de salida]
set -e
cd "$(dirname "$0")/.."
salida=${1:-lince-web}
mkdir -p "$salida"
fuentes=$(make -s fuentes)
emcc $EMCC_MAS -O3 -Wall -Wextra -Wno-unused-function -sUSE_SDL=2 -o "$salida/lince.js" $fuentes \
  -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=1048576 -sSTACK_SIZE=8388608 \
  -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sEXIT_RUNTIME=1 -sENVIRONMENT=web \
  -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ENV,ccall,addRunDependency,removeRunDependency -lidbfs.js \
  -sINCOMING_MODULE_JS_API=canvas,preRun,print,printErr,onExit,onAbort,wasmBinary
cp web/pagina.html "$salida/pagina.html"
sed -n 's/.*LINCE_VERSION "\(.*\)".*/\1/p' src/version.h > "$salida/version.txt"
echo "✅ Lince para la web en $salida/"
