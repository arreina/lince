# 🐆 Lince en el navegador

```bash
lince repartir mi_juego.lince --para web --nombre "Mi juego"
```

Hace `mi_juego-web.zip` (para itch.io), la carpeta `mi_juego-web` (para cualquier web) y `Mi juego.html`, el juego
entero en un solo archivo que se abre con doble clic.

## Cómo funciona

Lince se compila una vez a WebAssembly (`web/construir.sh`, con [Emscripten](https://emscripten.org)) y queda en
la carpeta `lince-web`, que viene con cada versión. Repartir un juego no compila nada: junta esa carpeta con el
juego empaquetado (`juego.paq`, como en Android).

- `lince.wasm` y `lince.js`: el intérprete, con SDL2 dentro.
- `pagina.html`: la plantilla de `index.html`. Descarga lo anterior, guarda las partidas en el navegador
  (IndexedDB), saca el teclado en el móvil y pide la pantalla completa. Los `{{HUECOS}}` los pone `repartir.c`.
- `src/web.c`: la parte en C. `presentar()` le devuelve el turno al navegador hasta el siguiente fotograma con
  Asyncify, y las tareas y los generadores usan las fibras de Emscripten.

## Probarlo

```bash
make web            # necesita emcc en el PATH
make test-web       # necesita Chrome, y Playwright y Pillow de Python
```

`tests/web/probar.py` ejecuta cada programa con `lince` y en Chrome, y compara lo que escribe y la imagen del
último fotograma. Con archivos detrás, solo esos.
