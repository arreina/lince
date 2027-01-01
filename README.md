<div align="center">

# 🐆 Lince

**Un lenguaje para hacer videojuegos, en español**

*Perspicaz · Preciso · Para todos*

---

[![Licencia MIT](https://img.shields.io/badge/licencia-MIT-6A2D72.svg)](LICENSE)
[![Versión](https://img.shields.io/badge/versión-2.15-F1BF00.svg)]()
[![Tests](https://img.shields.io/badge/tests-38%2F38-C60B1E.svg)]()
[![Plataformas](https://img.shields.io/badge/plataformas-Linux%20·%20Windows%20·%20Android-6A2D72.svg)]()

[🌐 Web](https://arreina.github.io/lince) · [🎮 Tu primer juego](https://arreina.github.io/lince/tutorial.html) · [📖 Manual](https://arreina.github.io/lince/manual.html)

</div>

---

Lince es un lenguaje de programación **para videojuegos**, **escrito en C puro** y **sin dependencias para compilarlo**, diseñado para que crear juegos en español sea natural, claro y accesible. La ventana, el dibujo, el teclado y el sonido vienen incluidos (SDL2, que se carga al abrir la ventana).

```lince
importar "juego"

juego.abrir("Mi primer juego", 800, 600)
sea x = 100

mientras juego.abierto() {
    si juego.tecla("derecha") { x = x + 300 * juego.dt() }
    si juego.tecla("izquierda") { x = x - 300 * juego.dt() }

    juego.limpiar([20, 20, 30])
    juego.circulo(x, 300, 20, "#ffc850")
    juego.texto("Flechas para mover", 10, 10, {"escala": 3})
    juego.presentar()          # muestra, espera a 60 fps y lee el teclado
}
```

Trece minijuegos (Pong, serpiente, rompeladrillos, pájaro saltarín, esquiva, memoria, tres en raya, un plataformas con cámara y sprites, una mazmorra de tiles con fantasmas que te persiguen, un paseo con animaciones generadas a partir de un solo dibujo, uno para el móvil, una aventura con menús y diálogos y uno de física) están en [`examples/`](examples/).

<p align="center">
  <img src="docs/img/08_plataformas.png" width="320" alt="Plataformas">
  <img src="docs/img/09_mazmorra.png" width="320" alt="Mazmorra">
  <img src="docs/img/10_paseo.png" width="320" alt="Paseo">
</p>

### Un juego completo: La Piedra del Lince

[`juegos/la_piedra_del_lince`](juegos/la_piedra_del_lince) es una aventura entera hecha con Lince: un pueblo, un bosque y una fortaleza dibujados en Tiled, diálogos, una tienda, cofres, enemigos, un jefe, partida guardada y créditos. Se juega con teclado, con mando o con el dedo en el móvil. Los gráficos, la música y los sonidos son de terceros con licencias libres (Kenney y OpenGameArt).

<p align="center">
  <img src="docs/img/juegos/la_piedra_del_lince.png" width="720" alt="La Piedra del Lince: la portada, la sabia Ura, el cofre de la llave y Grum">
</p>

## ¿Por qué Lince?

- **En español** — la programación no debería requerir saber inglés
- **Hecho para juegos** — ventana, dibujo 2D, imágenes y sprites, mapas de tiles, animaciones, partículas, escenas, texto, teclado, ratón, mandos (varios jugadores, cada uno con el suyo), sonido (WAV y OGG, con grupos de volumen y fundidos), física (con giros, polígonos, cuerdas y bisagras), cámara (con zoom, giro y pantalla partida), mapas de Tiled (también isométricos), luces, enemigos que piensan (estados, persecución, bandadas), capas, idiomas y colisiones en un solo módulo (`juego`)
- **Recarga en caliente** — guarda el archivo con el juego en marcha y se actualiza sin cerrar la ventana, con el jugador donde estaba; si hay un error, sale en la propia ventana
- **Sin dependencias para compilar** — un solo binario, compilado con `gcc` y `make` (SDL2 se carga al abrir la ventana)
- **Errores claros** — mensajes literales con número de línea exacto
- **Ejecutables autónomos** — `lince compilar` empaqueta tu programa en un único ejecutable, y `lince repartir` prepara el juego con su nombre y su icono: un `.zip` para itch.io, el instalador de Windows y un archivo único para Linux
- **Publica en todas partes** — el mismo juego para Windows, Linux, Mac, Android y el navegador, y preparado para itch.io, Google Play y Steam

## Instalación

### Descargar

En [Versiones](https://github.com/arreina/lince/releases/latest) está Lince ya compilado para Linux (`lince-X.Y.Z-linux.tar.gz`) y para Windows (`lince-X.Y.Z-windows.zip`, con SDL2 dentro). Se descomprime y se usa: `lince examples/01_pong.lince`. En Linux, para abrir ventanas hace falta SDL2 (`sudo apt install libsdl2-2.0-0`). Lo que ha cambiado en cada versión está en [NOVEDADES.md](NOVEDADES.md).

### Compilarlo en Linux

```bash
git clone https://github.com/arreina/lince.git
cd lince
make
sudo make install   # opcional
sudo apt install libsdl2-2.0-0   # para abrir ventanas
```

### Compilarlo en Windows (MSYS2, terminal UCRT64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc make mingw-w64-ucrt-x86_64-SDL2
git clone https://github.com/arreina/lince.git
cd lince && make
```

Desde Linux también se puede crear `lince.exe` con `make windows` (necesita MinGW).

### Compartir un juego

```bash
lince repartir mi_juego.lince --nombre "Mi juego" --icono icono.png
lince repartir mi_juego.lince --para windows      # el de Windows, desde Linux
lince repartir mi_juego.lince --para mac          # una .app para Mac, desde cualquier sistema
lince repartir mi_juego.lince --para web          # para el navegador: el .zip para itch.io y un solo .html
lince repartir mi_juego.lince --steam 480         # con la biblioteca de Steamworks y los pasos para subirlo
```

Crea la carpeta `mi_juego-linux` (o `mi_juego-windows`) y un `.zip` con ella, listo para subirlo a itch.io: el juego con sus imágenes y sonidos dentro, SDL2 y un `LEEME.txt`. Quien lo reciba lo descomprime y juega, sin instalar Lince. Y además, todo en un archivo: en Windows, el instalador `mi_juego-instalar.exe` (menú Inicio y se desinstala como cualquier programa); en Linux, `mi_juego.x86_64`, con SDL2 dentro, que se ofrece a ponerse en el menú de aplicaciones. Las imágenes y sonidos que nombra el código van dentro solos; los niveles u otros archivos, con `--incluir`.

### En un móvil Android

```bash
lince repartir mi_juego.lince --android --nombre "Mi juego"
```

Hace `mi_juego.apk`, para instalar el juego en un móvil Android, sin instalar nada más (Lince lo monta y lo firma él mismo a partir de la plantilla `lince-android.apk`, que viene con cada versión): a pantalla completa, con un mando en la pantalla como el de los juegos de móvil (`juego.mando_tactil()`: palanca y botones A/B que funcionan como un mando de verdad), `juego.toques()` y el botón «atrás» para salir. Ver [`android/LEEME.md`](android/LEEME.md).
Para publicarlo en Google Play, `lince repartir mi_juego.lince --aab --version 1 --version-nombre "1.0"` hace el `.aab` que pide Google Play, también firmado por Lince, y una carpeta con lo que pide la ficha de la tienda: el icono, el gráfico destacado, capturas del juego y una guía de Play Console.

## Uso

```bash
lince programa.lince              # ejecutar
lince nuevo mi_juego              # crear un juego nuevo listo para cambiarlo
lince compilar programa.lince     # crear un ejecutable autónomo
lince repartir juego.lince        # .zip (itch.io), instalador de Windows o archivo único de Linux
lince depurar programa.lince      # depurar paso a paso
lince comprobar programa.lince    # sin ejecutar: la sintaxis y avisos (--estricto, --json)
lince guia                        # cómo se programa en Lince (también para una IA) y la ayuda de cada función
lince formatear programa.lince    # dejarlo con el estilo de Lince
lince migrar .                    # pasar el código a la forma de la 2.0 (--comprobar: solo decir qué)
lince documentar libreria.lince   # la ayuda de sus comentarios, en Markdown
lince probar                      # las pruebas (prueba_*.lince), también las que juegan el juego solas, y qué código recorren
lince perfil juego.lince          # en qué se va el tiempo de cada fotograma
lince lsp                         # servidor de lenguaje para tu editor
lince                             # REPL interactivo
lince instalar https://github.com/usuario/paquete@v1.2   # con la versión fija (lince.paquetes)
lince ayuda
```

## El lenguaje

### Variables y tipos

```lince
sea nombre = "Ana"
fijo PI = 3.14159
sea lista notas = [9, 7, 10]
sea diccionario config = {"debug": verdadero, "version": 2}
```

### Funciones y closures

```lince
funcion factorial(numero n): numero {
    si n <= 1 { devolver 1 }
    devolver n * factorial(n - 1)
}

# Valores por defecto
funcion saludar(texto nombre, texto saludo = "Hola"): texto {
    devolver saludo + ", " + nombre
}

# Closures
funcion multiplicador(numero factor): funcion {
    devolver funcion(numero x): numero { devolver x * factor }
}
sea doble = multiplicador(2)
escribir(doble(5))   # 10
```

### Clases, herencia e interfaces

```lince
interfaz Forma {
    funcion area(): numero
}

clase Rectangulo implementa Forma {
    funcion crear(numero ancho, numero alto): nulo {
        mi.ancho = ancho
        mi.alto  = alto
    }
    funcion area(): numero { devolver mi.ancho * mi.alto }
}

clase Cuadrado extiende Rectangulo {
    funcion crear(numero lado): nulo {
        padre(lado, lado)
    }
}
```

### Generadores

```lince
generador pares(numero hasta): numero {
    para cada numero n en rango(hasta) {
        si n % 2 == 0 { producir n }
    }
}

para cada numero n en pares(10) {
    escribir(n)   # 0, 2, 4, 6, 8
}
```

### Tareas

Código que se para a esperar sin parar el juego: lo que pasa a lo largo del tiempo
se escribe en orden.

```lince
tarea ataque_jefe() {
    jefe.animar("cargar")
    esperar(0.8)              # solo se para esta tarea; el juego sigue
    para (i = 0; i < 3; i++) {
        disparar(jefe.x, jefe.y)
        esperar(0.2)
    }
}

ataque_jefe()                 # empieza ya y sigue sola en cada juego.presentar()
```

### Enumeraciones

```lince
enumeracion Color { Rojo Verde Azul }

sea c = Color.Rojo
elegir c {
    caso Color.Rojo  { escribir("rojo") }
    caso Color.Verde { escribir("verde") }
    otro             { escribir("otro") }
}
```

### Manejo de errores

```lince
intentar {
    sea datos = json.parsear(archivos.leer("partida.json"))
    escribir(datos["version"])
} capturar (ErrorRango e) {
    escribir("Clave no encontrada: " + e.mensaje)
} capturar (error e) {
    escribir("Error: " + e.mensaje)
} finalmente {
    escribir("Listo")
}
```

### Módulos

```lince
importar "matematica"
importar "archivos"
importar "json"

escribir(matematica.raiz(144))                          # 12
archivos.escribir("partida.json", json.texto({"nivel": 3}))
```

**Módulos disponibles:** `juego` (ventana, dibujo, sprites, entrada, mando, sonido) · `matematica` · `texto` · `archivos` · `tiempo` · `sistema` · `json` (partidas guardadas) · `pruebas`

## Ejecutables autónomos

```bash
lince compilar programa.lince
./programa
```

`lince compilar` crea un único ejecutable con tu programa, los archivos que importa y las imágenes y sonidos que nombra dentro (con `--incluir`, también niveles u otros archivos): se puede copiar a otra máquina sin instalar Lince; solo hace falta SDL2 si el juego abre una ventana. Soporta el 100 % del lenguaje y tarda milisegundos, porque el ejecutable lleva el propio intérprete.

**Rendimiento** (`make bench`, en segundos): `fib(30)` 0,3 · bucle de 5 millones de iteraciones 0,5 · diccionario de 50.000 claves 0,04.

## Tests

```bash
make test                              # tests del intérprete
make test-compilador                   # tests de los ejecutables
make test-todo                         # todo: minijuegos, módulo juego, editores, LSP, depurador y AddressSanitizer
```

```
✅ 38/38 tests del intérprete pasaron
✅ 15/15 tests del compilador pasaron
```

## Soporte para editores

| Editor | Resaltado | Snippets |
|--------|-----------|----------|
| VSCode | ✅ | ✅ |
| Sublime Text | ✅ | ✅ |
| Notepad++ | ✅ | — |

Instrucciones en [`editores/README.md`](editores/README.md).

## Estructura del proyecto

```
lince/
├── src/                    # código fuente en C
│   ├── main.c              # CLI y subcomandos
│   ├── lexer.c/h           # análisis léxico
│   ├── parser.c/h          # análisis sintáctico
│   ├── interprete.c/h      # evaluación
│   ├── corrutina.c/h       # una pila para cada tarea
│   ├── empaquetado.c/h     # lince compilar: crea ejecutables autónomos
│   ├── repartir.c/h        # lince repartir: carpeta y .zip para compartir un juego
│   ├── web.c/h             # el juego en el navegador (web/LEEME.md)
│   ├── steam.c/h           # la parte en C del módulo steam
│   ├── recarga.c/h         # recarga en caliente
│   ├── modulos.c/h         # módulos estándar
│   ├── juego.h             # módulo juego (SDL2 cargada en tiempo de ejecución, mezclador de sonido)
│   ├── repl.c/h            # REPL con historial
│   └── paquetes.c/h        # gestor de paquetes
├── tests/
│   ├── runner.lince               # tests del intérprete
│   ├── runner_compilador.lince    # tests de los ejecutables
│   ├── lince/                     # tests del intérprete
│   ├── compilador/                # tests del compilador
│   └── juego/                     # tests del módulo juego y de los minijuegos
├── examples/               # diez minijuegos
├── editores/               # soporte para editores
├── ESPECIFICACION.md       # especificación completa
└── Makefile
```

## Licencia

MIT — libre para usar, modificar y distribuir.

---

<div align="center">

*🐆 Lince — ágil, preciso, para hacer juegos*

</div>
