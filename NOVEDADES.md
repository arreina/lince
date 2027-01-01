# Novedades

Lo que trae cada versión de Lince. La CI publica cada versión en GitHub con el
apartado que le toca de este archivo.

## 2.15.0

Novelas visuales, vídeos, y publicar en más sitios: la web, Mac y Steam. Solo añade.

- **La web**: `lince repartir juego.lince --para web` hace el `.zip` para jugarlo en itch.io y el juego entero en
  un solo `.html`. En el ordenador y en el móvil, con sonido y partidas guardadas.
- **Mac**: `--para mac` hace una `.app` con todo dentro, para Intel y Apple, desde cualquier sistema. Antes,
  quien jugaba tenía que instalar SDL2.
- **Steam**: módulo `steam` (logros, estadísticas y marcadores), que sin Steam guarda en el aparato y así vale
  en todas partes. Y `lince repartir --steam` prepara lo que hay que subir y explica qué poner en su web.
- **Módulo `historia`**: la historia se escribe en un `.historia`, un texto que se lee como un guion de
  teatro (quién habla, qué se ve, qué se puede elegir). Lince pone la portada, seis huecos para guardar,
  volver atrás, historial, automático, saltar lo leído, galería, finales y opciones, con teclado, ratón,
  mando o dedo, y en horizontal o vertical. Lo que aún no está dibujado sale como una silueta.
- Con `@evento` la historia deja paso al código, para meter un minijuego; y con `"menu": falso`, una
  historia va dentro de otro juego.
- **`lince comprobar` lee los `.historia`**: escenas que no existen, condiciones a medias, dibujos que
  faltan y escenas a las que no se llega. También cuando comprueba el juego que la carga.
- **`lince compilar` y `lince repartir`** meten dentro el guion con los dibujos y sonidos que nombra.
- **Vídeos**: `juego.video` reproduce `.mpg` (MPEG-1), con su sonido. En una historia, `@video intro` lo pone a toda
  pantalla, y un `.mpg` vale como fondo que se repite. Va dentro del juego al compilarlo y repartirlo.
- Ejemplo nuevo: `17_novela`.
- **Cambia dónde guarda un juego repartido**: en la carpeta de su nombre y no en la del archivo, porque casi todos
  se llaman `juego.lince` y compartían partidas. Quien ya tuviera partidas las sigue viendo.
- **Arreglado al compilar y repartir**: los dibujos cuyo nombre se monta en el código (`"arte/{quien}.png"`) se
  quedaban fuera, y un módulo importado desde dos archivos se duplicaba, con sus variables por separado.

## 2.14.0

Juego en red, sombras, filtros de imagen y personajes hechos de huesos. Y para programar en Lince con
una IA, y para instalar paquetes sabiendo qué hacen. Solo añade, salvo que
`lince comprobar` ya no da por bueno un programa que no puede arrancar.

- **Módulo `red`**: partidas de 2 a 16 jugadores. Uno la crea, los demás se unen con su dirección o
  buscándola en la misma wifi. Sin servidor ni cifrado: por internet hay que abrir el puerto. Un paquete
  que lo use pide el permiso `red`, y el `.apk` lleva `INTERNET` solo si el juego lo importa.
- **Sombras**: `juego.luz` admite `"muros"` (un mapa, cajas, polígonos o cuerpos) y la luz no los atraviesa.
- **Filtros**: `juego.filtro` (ondas, onda expansiva, lente, remolino, pixelar, desenfocar, brillo, separar
  colores, tele y viñeta) y `juego.deformar` para hacer uno propio. No son *shaders*.
- **Huesos**: `juego.huesos` anima un personaje hecho de piezas, con mezcla entre animaciones, giros por
  código y el punto de cada hueso (la espada en la mano).
  Al repartir el juego, el `.json` del personaje va dentro con sus imágenes.
- Ejemplos nuevos: `15_linterna.lince` y `16_en_red.lince`.
- **`lince comprobar` mira también lo que se importa**: un archivo, un módulo o un paquete que no está,
  o un error de sintaxis en un archivo importado, son errores y sale con 1. Antes decía «Sintaxis
  correcta». El editor avisa de los `importar` de archivos y módulos que no existen.
- **`lince comprobar --estricto`**: sale con 1 si hay avisos. **`--json`**: el resultado para otro programa.
- **`lince guia`**: cómo se programa en Lince, en corto, y la especificación por temas y por funciones
  (`lince guia juego.colision`), sin internet.
- **`lince nuevo` deja un `AGENTS.md`** que explica a una IA cómo trabajar con el juego.
- **Permisos de los paquetes**: `lince instalar` dice, antes de instalar, si el paquete ejecuta
  programas, toca archivos o el entorno, enseña anuncios o hace compras, y en qué línea. Se apunta en
  `lince.paquetes`. La pregunta sale ahora después de bajarlo, no antes.
- **Seguridad: actualiza antes de usar `lince instalar` en un juego de otra persona.** Un
  `lince.paquetes` preparado para ello podía ejecutar órdenes en tu ordenador, escribir fuera de
  `paquetes/` o bajar de un sitio distinto del que decía. Ahora Lince llama a `curl` directamente, sin
  pasar por la consola del sistema, y comprueba nombres y direcciones.
- **Arreglado:** `archivos.listar` tampoco pasa ya por la consola: con comillas o `$` en la ruta podía
  ejecutar una orden. Y `lince probar` y las capturas de `lince repartir` fallaban en una carpeta con un
  apóstrofo.

## 2.13.1

Un arreglo de los niveles de altura, encontrado por Bichito.

- **Ya no se queda uno encajado a media rampa.** Subiendo una rampa en diagonal, el personaje se
  paraba a mitad (altura 0,5) y no podía ni seguir ni apartarse. A media rampa no se está en un
  nivel sino entre dos, y antes se redondeaba a uno solo: con eso, las casillas del otro nivel
  —incluido el bancal o la pasarela a la que se subía— se volvían pared. Ahora valen los dos
  niveles que la rampa une, así que se puede salir de ella hacia el suelo de donde se venía y
  entrar en el bancal al que se sube sin tener que llegar justo al final.

  Lo que no cambia: el borde de un bancal sigue siendo pared, por debajo de una pasarela se sigue
  pasando, y una altura entera (lo normal, fuera de las rampas) se comporta exactamente igual que
  antes. Pasaba con las rampas de los cuatro sentidos por igual, no solo con las del eje x.

## 2.13.0

Los niveles de altura en los mapas isométricos de Tiled, como los pidió Bichito: huertos en bancales, una pasarela sobre el arroyo y escaleras entre ellos. Solo añade: un mapa sin niveles funciona exactamente como antes.

- **Niveles**: cada nivel es una capa de suelo con la propiedad `altura` (0, 1, 2...) y su desplazamiento vertical; las capas de objetos con `altura` la dan a sus objetos (`objeto["altura"]`). `mapa["niveles"]` y `mapa["paso_altura"]` dicen lo que tiene el mapa.
- **El orden de dibujo, con niveles**: lo de encima de un bancal queda delante de su bancal, lo que está delante de un bancal lo tapa, y lo de debajo de una pasarela queda detrás de ella.
- **`mapa.mover` por niveles**: apunta en la cosa su `"altura"` y solo la deja pisar el suelo de su nivel (no se cae por el borde de un bancal ni se mete en él desde abajo). Las **rampas** y escaleras (un tile con la propiedad `rampa`: `"x+"`, `"x-"`, `"y+"` o `"y-"`) llevan de un nivel al de encima, subiendo poco a poco. Por debajo de una **pasarela** (una capa con la propiedad `pasarela`) pasa lo que va por abajo. Las paredes de una capa con `altura` solo lo son en su nivel.
- **`mapa.altura(mapa, x, y)`**: el nivel del suelo en un punto (en una rampa, lo que ha subido). **`mapa.a_dibujo`** dibuja en su nivel y **`mapa.a_mapa`** da también el nivel de lo que se ve.
- **`"ajuste"` en `mapa.profundidad`**: un poco detrás (−1) o delante (1) de lo que está en el mismo sitio, como la sombra justo detrás del personaje.
- **Lo que tapa al personaje, semitransparente**: `mapa.tapa(mapa, objeto, cosa)` (¿le tapa el pecho o la cabeza?) y la opción `"transparente"` de `mapa.dibujar_tiled`, que lo hace sola con los tiles.
- **`mapa.velocidad(mapa, dx, dy, rapidez)`**: arriba en el mando es arriba en la pantalla, no en diagonal sobre la rejilla.
- Ejemplo nuevo en la página del módulo `juego`: «Bancales, rampas y pasarelas».

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.13.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.13.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.13.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.13.0.vsix` |

## 2.12.2

- **La biblioteca de anuncios de Google, al día**: Google Mobile Ads 25.5.0 (era la 24.9.0, que ya avisaba de que estaba desactualizada) y el consentimiento (UMP) 4.0.0. Para el juego no cambia nada. Probado en el emulador de Android 16: el formulario de consentimiento, el anuncio de prueba entero y `resultado()` con la recompensa.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.12.2-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.12.2-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.12.2.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.12.2.vsix` |

## 2.12.1

Un arreglo de Android que encontró Chatarrabot.

- **Arreglado: en Android, la app se quedaba congelada al acabar el juego** (`juego.salir()`, la X o «atrás»). Al cerrar, Lince vaciaba todos los archivos abiertos (`fflush(NULL)`), también el que lee el hilo que pasa lo escrito a `adb logcat`, que lo tiene cogido mientras espera; como ya nadie escribía, esperaba para siempre. Ahora vacía solo la salida del juego. Probado 20 veces seguidas en el emulador de Android 16, también con un juego que importa `anuncios` (`tests/android/cerrar.sh`).
- **`sistema.salir()` en Android cierra sin fallo** (antes acababa en un `SIGABRT` de Android al cerrar).

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.12.1-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.12.1-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.12.1.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.12.1.vsix` |

## 2.12.0

Lo otro que pidió Chatarrabot: anuncios recompensados y compras en Google Play, para los juegos de Android que los quieran. Solo añade: nada de la 2.0 cambia, y un juego que no los importa queda exactamente igual.

- **Módulo `anuncios`**: anuncios recompensados («mira un anuncio y consigue una vida»), solo cuando el juego llama a `anuncios.mostrar()`: ni banners, ni anuncios al abrir, ni a ratos. `configurar`, `preparar`, `estado`, `mostrar`, `resultado` (una sola vez, con recompensa solo si Google confirma que se vio entero), el consentimiento de Europa (`pedir_consentimiento`, `consentimiento`, `personalizados`) y los anuncios de prueba de Google mientras no se diga otra cosa.
- **Módulo `compras`**: productos que se compran una vez y son para siempre, con Google Play Billing. `consultar_productos` y `productos` (con el precio en la moneda del jugador), `comprar` y `resultado_compra` (`"comprado"` solo cuando Google ha confirmado la compra; las pendientes, aparte), `restaurar` y `comprados`.
- **Las bibliotecas de Google y sus permisos, solo en los juegos que importan cada módulo**: `lince repartir --android` / `--aab` elige la variante de la plantilla (anuncios, compras o las dos), pone en el manifiesto el identificador de la app de AdMob que está en el código (o `--anuncios-app`) y el paquete del juego en los proveedores de Google. La guía de la ficha de Google Play dice lo que hay que declarar.
- **Se simulan en el ordenador**: `LINCE_ANUNCIOS=completar` (o `cerrar`, `fallar`, `sin_conexion`, `no_disponible`) y `LINCE_COMPRAS="comprar=comprado;tiene=id;precio=3,99 €"`, también con las opciones `"anuncios"` y `"compras"` de `juego.jugar()`.
- La plantilla de Android pasa de unos 2,5 MB a unos 15 MB (las bibliotecas de Google de las variantes); se hace con Gradle (`android/servicios/`).

Probado en el emulador de Android 16: el consentimiento y la petición del anuncio llegan a Google, y las compras sin Play Store dicen «no_disponible». Falta verlo en un móvil de verdad con el anuncio de prueba entero (en el emulador sin pantalla, el vídeo de prueba de Google no se reproduce) y una compra con una cuenta de pruebas de Play Console.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.12.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.12.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.12.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.12.0.vsix` |

## 2.11.0

Lo que pidió Chatarrabot, un puzle para Android hecho con Lince: un arreglo de los toques en el móvil, gestos de deslizar y saber si hay conexión. Solo añade: nada de la 2.0 cambia.

- **Arreglado: en Android, un toque muy rápido caía más abajo.** Si el dedo bajaba y subía entre dos fotogramas, `juego.toques()` lo daba desplazado cuando el juego tenía bandas arriba y abajo (unos 65 píxeles en un móvil de 1080 × 2400 con un juego de 360 × 640): SDL ya da esas coordenadas sin las bandas, y Lince las quitaba otra vez. Ahora sale en el mismo sitio que un toque largo.
- **Arreglado: `juego.clic()` perdía los clics y los toques rápidos** que bajan y suben entre dos fotogramas (uno de cada dos con `adb shell input tap`). Ahora cuentan en un fotograma.
- **`juego.deslizamiento([opciones])`**: el gesto de deslizar el dedo (o arrastrar con el ratón), en el fotograma en que se levanta: su dirección (`"arriba"`, `"abajo"`, `"izquierda"` o `"derecha"`), `dx`, `dy`, `desde`, `hasta` y `duracion`. Opciones: `distancia`, `zona`, `duracion_maxima`, `diagonal` y `margen_diagonal`. **`juego.deslizando()`**, el gesto mientras se hace, para dibujar una flecha. Ejemplo nuevo: `examples/14_deslizar.lince`.
- **`"30:deslizar:100:300:250:300"` en el guion de pruebas** (en `juego.jugar` y `LINCE_JUEGO_GUION`), y un segundo dedo (`"toque2"`, `"deslizar2"`) para probar gestos con dos. `LINCE_JUEGO_GRABAR_GUION` apunta también los toques y los deslizamientos.
- **`sistema.conexion()`**: `"con_conexion"`, `"sin_conexion"` o `"desconocida"`, sin abrir ninguna conexión, en Linux, Windows y Android; y **`sistema.conexion_medida()`**, si son datos móviles. En las pruebas, `LINCE_CONEXION` y la opción `"conexion"` de `juego.jugar`.
- **El permiso de la red, solo en los juegos que lo usan**: `lince repartir --android` / `--aab` pone `ACCESS_NETWORK_STATE` solo si el juego llama a `sistema.conexion()`. La plantilla de Android trae ahora *variantes* (lo que solo llevan algunos juegos), que es por donde vendrán los anuncios y las compras en la 2.12.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.11.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.11.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.11.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.11.0.vsix` |

## 2.10.1

Arreglos de los módulos que encontró Bichito, y uno que encontramos de paso.

- **Un archivo importado con `como` es un solo módulo en todo el programa**: si otro archivo lo importa también, ve el mismo, con su mismo estado (antes cada `importar ... como` hacía una copia aparte, y lo que guardaba una no lo veía la otra).
- **Las variables de un módulo importado con `como` se leen con su valor de ahora**: `a.valor` después de `a.poner(5)` da 5 (antes daba el valor del momento de importarlo).
- **Llamar a una función de otro módulo sin los parámetros que tienen valor por defecto** ya funciona (`a.suma(1)` con `funcion suma(numero x, numero y = 10)`); antes daba error.
- **`sistema.salir()` vuelve a existir**: desde la 2.6.0, al añadir `sistema.ejecutable()`, se había quedado fuera del módulo.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.10.1-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.10.1-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.10.1.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.10.1.vsix` |

## 2.10.0

Lo que pidió Bichito al usar la 2.8 para dejar de mantener su propio código, y un fallo que encontró. Solo añade: nada de la 2.0 cambia.

- **Arreglado: importar `juego` desde un módulo importado con `como`** (`importar "./m" como m`, donde `m` importa `juego`) duplicaba el estado del juego: `juego.escena_nueva()` decía siempre que sí y los diálogos del programa no se dibujaban. Ahora la parte en Lince de un módulo corre una sola vez en cada programa, se importe desde donde se importe.
- **`"alfa"` en `mapa.dibujar_tile` y `mapa.dibujar_objeto`**: lo que tapa al personaje, semitransparente (`{"alfa": 110}`), sin volver a cargar la imagen.
- **Las piezas grandes se ordenan por el centro de su huella**: una casa de 3 × 3 casillas, con las propiedades `huella_columnas` y `huella_filas` en su tile de Tiled, ya no tapa a quien está delante de su fachada.
- **`mapa["tiles"]`**: cada tile de los tilesets, por su número, con su `ancho`, su `alto` y sus `propiedades`.
- **`mapa.tiled` sin la ventana abierta**, para cargar un mapa en una prueba.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.10.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.10.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.10.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.10.0.vsix` |

## 2.9.0

Google Play de verdad: `lince repartir --aab` deja el juego listo para subirlo a la tienda. Solo añade: nada de la 2.0 cambia.

- **El icono del juego** en el `.apk` y el `.aab` (`--icono`, o `icono.png` junto al juego), como en los paquetes de escritorio.
- **`--version-nombre "1.2"`**: la versión que ve el jugador en la tienda (`--version` sigue siendo el número que sube en cada `.aab`).
- **La ficha de la tienda**, en la carpeta `juego-google-play/`: el icono de 512 × 512, el gráfico destacado de 1024 × 500, capturas del juego jugando solo (en los fotogramas de `--capturas`, con `--guion "30:espacio"` pulsado), el certificado de la llave de subida y un `LEEME.txt` con lo demás que pregunta Play Console (seguridad de los datos, clasificación, público objetivo...).
- Avisa si el `--id` empieza por `org.lince.`: en Google Play no se puede cambiar después.
- Lince escribe PNG sin transparencia cuando hace falta (las capturas y el gráfico, como los pide Google).

Falta probarlo subiendo uno de verdad a Play Console, que necesita la cuenta de desarrollador del autor.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.9.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.9.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.9.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.9.0.vsix` |

## 2.8.0

Tiled isométrico, lo que pidió Bichito. Solo añade: nada de la 2.0 cambia.

- **`juego.mapa.tiled` lee mapas isométricos** (casillas en rombo, como 32 × 16) y `mapa.dibujar_tiled` los dibuja de atrás adelante, con la cámara, la opacidad, el desplazamiento, los tiles animados y los tiles más altos que la casilla. Todo se piensa en la **rejilla lógica** del mapa: ahí están los objetos de Tiled y ahí trabajan `mapa.mover`, `mapa.camino`, `mapa.casilla_en` y `mapa.solido`.
- **`mapa.a_dibujo(mapa, x, y)`** y **`mapa.a_mapa(mapa, x, y)`**: de la rejilla lógica a donde se dibuja, y al revés (dónde ha hecho clic el jugador). En un mapa ortogonal no cambian nada, así que el mismo código sirve para los dos.
- **Delante y detrás**: `mapa.dibujar_tiled(mapa, "piezas", {"ordenar": 1})` pone cada tile en la capa 1 más su **profundidad**, y el personaje va a `juego.capa(1 + juego.mapa.profundidad(mapa, yo))`. También vale en los mapas ortogonales vistos desde arriba.
- **Tilesets de imágenes sueltas** («colección de imágenes» en Tiled): cada tile, una imagen de su tamaño (casas, fuentes, árboles).
- **Objetos con imagen**: llegan con su `tile` y su `base` (por donde pisan), y `mapa.dibujar_objeto(mapa, objeto, {"ordenar": 1})` los dibuja en su sitio, por delante o por detrás de los personajes. Y `mapa.dibujar_tile` para cualquier tile del mapa.
- **`abrir(..., {"escala_entera": verdadero})`**: al agrandar la ventana o en pantalla completa, solo por 2, 3, 4...: el pixel art, sin píxeles de dos tamaños.
- Un ejemplo nuevo en la página del módulo: un pueblo isométrico.
- Una biblioteca o un programa puede tener ya más de 256 nombres en el mismo ámbito, y cada llamada a una función gasta menos memoria.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.8.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.8.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.8.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.8.0.vsix` |

## 2.7.0

Paquetes de escritorio: `lince repartir` deja el juego listo para pasarlo, instalarlo o subirlo a itch.io, con su nombre y su icono. Solo añade: nada de la 2.0 cambia.

- **`--nombre "La piedra del lince"`** y **`--icono icono.png`** (o `icono.png` junto al juego): el ejecutable se llama como el juego y lleva su icono, también en la ventana y en la barra de tareas. En Windows, además, el juego ya no abre una consola.
- **El instalador de Windows**, `juego-instalar.exe`: se instala con doble clic solo para quien lo abre (sin permiso de administrador), con su acceso en el menú Inicio y, si se quiere, en el escritorio, y se desinstala desde Configuración → Aplicaciones como cualquier programa. No hace falta NSIS ni nada más: el instalador es el propio juego.
- **El archivo único de Linux**, `juego.x86_64`: lleva SDL2 dentro y funciona con doble clic en casi cualquier Linux (sin FUSE, que pediría una AppImage). La primera vez pregunta si ponerse en el menú de aplicaciones con su icono; `--desinstalar` lo quita.
- **El `.zip`, listo para itch.io**: lleva su `.itch.toml`, así que se sube tal cual.
- **El juego de Windows desde Linux** (y al revés) con `--para windows` o `--para linux`, con el Lince de ese sistema de esta versión en `~/.lince/windows` o `~/.lince/linux`.
- `lince.exe` tiene icono, y en Windows las rutas con tildes o eñes van bien en todo Lince (los textos de Windows van en UTF-8).
- La descarga de Linux lleva SDL2 al lado de `lince`: si el sistema no la tiene, Lince usa esa.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.7.0-linux.tar.gz` | Lince para Linux (x86_64), con SDL2 al lado por si el sistema no la tiene |
| `lince-2.7.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.7.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.7.0.vsix` |

## 2.6.1

Arreglos de las pruebas de juegos de la 2.6.0, tras revisar el código.

- **Las rutas de una prueba se buscan junto a ella**: el juego, las capturas y las referencias. Antes dependían de la carpeta desde la que se lanzaba `lince probar`, y desde otra carpeta `igual_que_antes` no encontraba la referencia, guardaba otra nueva y la prueba pasaba sin comparar nada. El juego se juega desde su carpeta, como cuando se lanza a mano.
- **Cada `jugar()` deja sus capturas en su propia carpeta** (`capturas/prueba_x_1`, `capturas/prueba_x_2`...): antes, un segundo `jugar()` pisaba las capturas del primero.
- **El guion avisa de las teclas y los botones que no conoce** (`"30:drecha:20"`): antes se saltaban sin decir nada y el juego se jugaba sin pulsarlas.
- Una `carpeta` con ruta absoluta (`/tmp/capturas`, `C:\capturas`) ya no se crea dentro de la carpeta actual.
- `pixel()` ya no puede dar los colores de antes cuando la captura se reescribe en el mismo segundo con el mismo tamaño.
- `jugar()` deja las variables de entorno como estaban, también si no estaban o si el juego no se pudo lanzar. Para eso, **`sistema.establecer_entorno(clave, nulo)`** quita una variable.
- Sin límite en la lista de capturas, `comparar_imagenes` una sola vez en `igual_que_antes`, y `pixel` y `comparar_imagenes` leen también las imágenes que van dentro de un juego empaquetado.
- Preguntar por una tecla que no está en la lista de Lince antes de abrir la ventana ya no puede cerrar Lince de golpe.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.6.1-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.6.1-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.6.1.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.6.1.vsix` |

## 2.6.0

Pruebas de juegos: que `lince probar` juegue el juego solo. Solo añade: nada de la 2.0 cambia.

- **`juego.jugar(archivo[, opciones])`**: juega el juego en otro proceso, sin ventana y siempre igual (fotogramas de 1/60 s, la misma semilla, partidas guardadas vacías), con un **guion** de teclas, botones del mando y toques (`"30:derecha:20"`, `"40:mando1:a"`, `"70:toque:240:135"`; también el texto que graba `LINCE_JUEGO_GRABAR_GUION`), y guarda como PNG las **capturas** de los fotogramas que se pidan. Devuelve lo que escribió, si terminó bien y las capturas.
- **`juego.igual_que_antes(captura, nombre)`**: la primera vez guarda la captura como referencia; luego dice si se ve igual, y si no, cuánto ha cambiado y deja una imagen con lo que cambia en magenta. **`lince probar --aceptar`** da por buenas las capturas nuevas.
- **`juego.pixel(ruta, x, y)`** y **`juego.comparar_imagenes(a, b[, opciones])`**, con `tolerancia` y `margen` para lo que puede cambiar un poco.
- `lince probar` enseña las referencias nuevas (📸) y la cobertura cuenta también el código del juego que se ha jugado.
- **`sistema.ejecutable()`**: la ruta del propio lince.
- Los PNG que guarda Lince (`guardar_imagen`, las capturas) salen **comprimidos**: una captura de 480×270 pasa de 500 KB a unos pocos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.6.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.6.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.6.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.6.0.vsix` |

## 2.5.0

Enemigos con cabeza. Solo añade: nada de la 2.0 cambia. Todo está escrito en Lince (en `juego.lince`), así que se puede usar suelto, leer y copiar para hacer una versión propia.

- **`juego.pensar(cosa, estados)`**: estados con los nombres que quieras (patrullar, perseguir, atacar, huir...), cada uno con su `"hacer"` (que devuelve a qué estado pasar) y, si quieres, `"entrar"` y `"salir"`. La cosa guarda su `"estado"`, `"estado_anterior"` y `"tiempo_estado"`. Desde fuera, **`juego.cambiar_estado(cosa, nombre)`**.
- **`juego.ve(cosa, objetivo)`**: si lo ve, con `distancia`, `vision` (lo ancho que ve), `mira` y un `mapa` cuyas paredes tapan. Y **`juego.distancia(a, b)`**.
- **Movimientos** que devuelven una velocidad `[vx, vy]`: **`seguir`** (con `"frenar"`, y con `"mapa"` por el camino más corto), **`huir`**, **`rodear`**, **`patrullar`** (con `"ida_y_vuelta"` y `"espera"`), **`esquivar`** (las paredes de un mapa o una lista de cosas) y **`en_grupo`** (como una bandada).
- **`juego.mezclar(movimientos[, máximo])`** los suma con su peso y **`juego.dirigir(cosa, velocidad[, rapidez])`** la pone en la cosa, con inercia si se le da rapidez.
- Dos ejemplos nuevos en la página del módulo: un guardia que patrulla, te ve y te persigue por el mapa, y una bandada de murciélagos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.5.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.5.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.5.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.5.0.vsix` |

## 2.4.0

Luces y oscuridad. Solo añade: nada de la 2.0 cambia.

- **`juego.luz(x, y, radio[, opciones])`**: una luz en el mundo, con su `color`, su `intensidad` y su forma: redonda o un **cono** (una linterna) que apunta hacia su `angulo` con su `apertura`. Respeta la cámara, también con zoom, giro y pantalla partida.
- **`juego.dibujar_luces(ambiente)`**: oscurece lo dibujado hasta ese color salvo donde hay luz, y las luces de colores se suman. Va después del mundo y antes del marcador, o con `"capa"`.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.4.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.4.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.4.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.4.0.vsix` |

## 2.3.0

Accesibilidad. Solo añade: nada de la 2.0 cambia.

- **«Accesibilidad» en la pantalla de opciones** (`juego.menu_opciones()`), que se guarda y se aplica sola como el resto:
  - **Tamaño del texto**: normal, grande o muy grande, para todo el texto del juego. Los menús lo miden y siguen cabiendo.
  - **Subtítulos** de los sonidos que el juego marque con `reproducir(s, {"subtitulo": "Puerta"})`, con una flecha si suenan por un lado.
  - **Daltonismo**: un filtro que corrige los colores de todo lo que se ve (protanopía, deuteranopía o tritanopía) para que se distingan los que se confunden.
  - **Quitar el temblor de la cámara y los destellos blancos.**
- **`juego.accesibilidad([opciones])`**: lo mismo desde el código del juego, y para saber qué ha elegido el jugador.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.3.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.3.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.3.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.3.0.vsix` |

## 2.2.0

La pantalla de opciones. Solo añade: nada de la 2.0 cambia.

- **`juego.menu_opciones()`**: la pantalla de opciones de cualquier juego, ya hecha.
  - Trae el volumen de la música, los efectos y las voces, la pantalla completa (salvo en el móvil), los controles (si hay acciones) y el idioma (si hay idiomas).
  - Se maneja con teclado, mando, ratón o dedo.
  - Lo que se cambia **se guarda solo** y se vuelve a aplicar al abrir el juego la próxima vez.
- **Opciones propias del juego**: `{"propias": [...]}` añade las del juego (una lista para elegir, sí o no, o un número), y `juego.opcion(clave, defecto)` las lee.
- **Los menús se mueven también con izquierda y derecha** donde hay algo que cambiar.
- Arreglado: `lince formatear` tomaba por el operador «o» una variable que se llama `o` (o `y`) al principio de una línea, y escribía `o ["x"] = 1`.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.2.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.2.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.2.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.2.0.vsix` |

## 2.1.0

Sonido amortiguado y tonos de ambiente. Solo añade: nada de la 2.0 cambia.

- **`juego.amortiguar(cuanto[, {fundido}])`**: apaga la mezcla entera, como oírla desde otra
  habitación o debajo del agua. 0 es nítido y 1 muy apagado. No es bajar el volumen: se van los
  agudos y queda el cuerpo del sonido, que es otra cosa.
- **`"nitido"` en `reproducir()` y `cambiar_voz()`**: esa voz no pasa por `amortiguar()`. Sirve
  para amortiguar todo el entorno y dejar que un detalle se siga oyendo con claridad.
- **`"amortiguado"` (0 a 1) en `reproducir()` y `cambiar_voz()`**: una voz apagada ella sola, para
  lo que suena tras una puerta o al fondo de la sala. Con `"fundido"` cambia poco a poco.
- **`juego.crear_tono(frecuencia, segundos[, {forma, volumen}])`**: un tono sostenido como sonido,
  sin archivos, para las capas de ambiente. Formas: `"seno"`, `"cuadrada"`, `"sierra"`,
  `"triangulo"` y `"ruido"`. No lleva rampa en los extremos y dura un número entero de ciclos, así
  que en bucle empalma sin chasquido.
- **`juego.pitido()` ahora devuelve el número de la voz**, como `reproducir()`, para poder
  cambiarla o pararla. Antes devolvía `nulo`; nada que dependiera de eso se rompe.

El filtro es de un polo y va de 18 kHz a 260 Hz. Se recalcula una vez por bloque de audio (unos
23 ms) en vez de por muestra: se oye igual de suave y ahorra un `exp()` por muestra y por voz.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.1.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.1.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.1.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.1.0.vsix` |

## 2.0.0

Una limpieza, no un lenguaje nuevo: lo que la 1.9 avisaba como obsoleto ya no está, y cada cosa
se hace de una sola manera. Cada cambio lo aprobó el autor uno por uno (`PROPUESTA_2.0.md`).
**Para pasar un juego de la 1.x: `lince migrar .`** (con `--comprobar`, solo dice qué cambiaría).

- **El módulo `juego`, con partes**:
  - La física, en `juego.fisica.*`: `mundo`, `cuerpo`, `avanzar`, `quitar`, `tocando`, `empujar`, `bisagra`, `cuerda`, `quitar_union`, `puntos_union`, `centro`, `puntos` y `dibujar`.
  - Los mapas, en `juego.mapa.*`: `crear`, `tiled`, `casilla`, `poner`, `solido`, `casilla_en`, `buscar`, `mover`, `dibujar`, `dibujar_tiled` y `camino`.
  - Lo demás sigue como estaba.
- **Una sola forma**:
  - `reproducir`, `musica` y `texto`, solo con opciones.
  - Una sola `colision(a, b)` para puntos, cajas y círculos; ya no están `colision_circulos`, `colision_circulo_rect` ni `dentro`.
  - En vez de `posicion_camara()`, `camara_actual()`.
- **Nombres que siguen la misma regla**: `guardar_partida`, `cargar_partida`, `olvidar_partida`, `quitar_particulas` y `"angulo"` en la cámara.
- **El lenguaje**:
  - Sin `val`: un parámetro sin nada ya era por valor.
  - Lo que se hace con un texto es un método suyo: `t.dividir(",")`, `t.posicion("a")`… El módulo `texto` se queda con `unir`, `formato`, `decimales` y `miles`.
  - Ya no están `texto.a_numero`, `de_numero`, `repetir` ni `es_vacio`: se usan `a_numero(t)`, `a_texto(n)`, `t * n` y `t == ""`.
- **Los tipos, comprobados al ejecutar**: darle a una variable con tipo un valor de otro tipo, un campo con tipo y los tipos de clase dan `ErrorTipo` (en la 1.x solo se miraba el valor inicial).
- **El código de la 1.x no falla en silencio**:
  - Al ejecutar, lo quitado da un error que dice cómo es ahora: «Esto es de la 1.x, y en la 2.0 cambió: juego.cuerpo → juego.fisica.cuerpo».
  - `lince comprobar` y el editor lo avisan sin ejecutar.
- **La 2.x se congela** como la 1.x: desde aquí solo se añade lo que no rompe juegos ya escritos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-2.0.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-2.0.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-2.0.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-2.0.0.vsix` |

## 1.9.0

Prepara la 2.0. Todo lo de antes sigue funcionando; lo que la 2.0 cambiará avisa, y `lince migrar` lo
cambia solo. Es la última versión que añade cosas: desde aquí, la 1.x solo recibe arreglos.

- **Lo de la 2.0, ya en la 1.9** (lo decidido está en `PROPUESTA_2.0.md`):
  - `juego.fisica.*` (`juego.fisica.mundo`, `.cuerpo`, `.avanzar`…) y `juego.mapa.*` (`juego.mapa.crear`, `.mover`, `.dibujar`…).
  - Una sola `juego.colision(a, b)` para puntos `[x, y]`, cajas `[x, y, ancho, alto]` y círculos `{"centro": [x, y], "radio": r}`.
  - `guardar_partida`, `cargar_partida`, `olvidar_partida` y `quitar_particulas`.
  - `"angulo"` en la cámara, como en `dibujar`.
  - Lo que se hace con un texto, como método suyo: `t.dividir(",")`, `t.posicion("a")`, `t.extraer(0, 3)`…
- **Lo viejo avisa**: al ejecutar, una vez por cada cosa (`⚠️ Obsoleto en línea 12: juego.cuerpo → juego.fisica.cuerpo`), y en `lince comprobar` y el editor sin ejecutar. Con `LINCE_OBSOLETOS=0` no avisa.
- **`lince migrar`**: pasa el código a la forma de la 2.0, tocando solo lo que cambia (los comentarios y los espacios se quedan). Con `--comprobar` dice qué cambiaría y sale con 1 si hay algo; lo que no puede saber solo lo marca con ✋. Los ejemplos, el juego, la web y las pruebas de Lince ya están migrados con él.
- **`val` ya no hace falta**: es lo mismo que no poner nada, avisa y `lince migrar` lo quita.
- **Los tipos que en la 2.0 serán un error**, avisando: darle a una variable con tipo un valor de otro tipo, un campo con tipo, y los tipos de clase (`sea Punto p = Otra()`).
- Arreglado: `lince comprobar` y el editor creían ver un error de sintaxis en los archivos con muchos avisos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.9.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.9.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.9.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.9.0.vsix` |

## 1.8.0

Varios jugadores en el mismo equipo. Nada de lo que ya funcionaba cambia. (No hay 1.7: era la de
rendimiento, y al medir los juegos se vio que no hacía falta; ver PENDIENTE.md.)

- **Cada mando, un jugador** (y el teclado, otro): `juego.menu_jugadores()` es la pantalla de «pulsa un botón para unirte», y `juego.unirse()` sirve para hacer una propia. `juego.jugadores()` dice quién juega y con qué.
- **Controles por jugador**: las acciones se definen una vez, como siempre, y `juego.accion("saltar", 2)`, `juego.direccion("izquierda", "derecha", 2)`, `combo`, `pulsaciones`, `mantenida` y `estado_accion` con el número de jugador solo miran su mando (o el teclado, si es el suyo).
- **Con la pantalla partida**: `juego.pantalla_partida(n)` da la zona de cada jugador para `camara()`.
- **Los mandos conservan su número**: si se desconecta uno, los demás siguen siendo los mismos jugadores, y al volver a conectarlo vuelve a su sitio (`jugadores()` dice si está `conectado`, para pausar). `juego.mando_conectado(n)` y `juego.vibrar(segundos, fuerza, mando)` para uno solo.
- **Pruebas con mandos de mentira**: `LINCE_JUEGO_GUION` acepta botones y ejes de un mando (`5:mando2:a:1`).

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.8.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.8.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.8.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.8.0.vsix` |

## 1.6.1

Un arreglo de rendimiento.

- **Sin tirón en el primer destello**: la primera vez que se dibujaba algo con `"blanco"` (el destello de un golpe), Lince volvía a leer la imagen entera para hacer su silueta blanca. Con una hoja de sprites grande, el juego se quedaba congelado unos 90 ms justo al dar el primer golpe. Ahora la silueta se hace solo del cuadro que se dibuja, a partir de la transparencia que se guarda al cargar la imagen: el fotograma más lento de la demo de lucha ha pasado de 93 ms a menos de 5.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.6.1-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.6.1-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.6.1.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.6.1.vsix` |

## 1.6.0

Física y sonido. Nada de lo que ya funcionaba cambia.

- **Cuerpos que giran**: con `"gira": verdadero` un cuerpo de `juego.fisica()` vuelca, rueda, se apila y cae de canto, con su `angulo` (en grados, el de `dibujar`) y su `vgiro`. Con `"puntos"`, un **polígono** convexo: rampas, cuñas, piedras. Las pilas se quedan quietas (impulsos que empiezan donde lo dejó el paso anterior, como en Box2D Lite). `empujar(c, fx, fy, punto)` lo hace girar si el golpe no es en el centro. Escrita en Lince, como el resto de la física: unas 20 cajas que giran caben en 3 ms por fotograma.
- **Uniones**: `juego.bisagra(mundo, a, b, [x, y])` clava dos cuerpos por un punto (puertas, péndulos, cadenas, puentes) y `juego.cuerda(mundo, a, b)` no deja que se alejen más que su largo (o, `"rigida"`, es una barra). `puntos_union()` para dibujarlas.
- **Círculo contra caja de verdad**: una pelota que cae en la esquina de una caja resbala, ya no se queda apoyada en el aire.
- **`juego.poligono(puntos, color)`** dibuja polígonos rellenos (o solo el borde), y `juego.dibujar_cuerpo(c)` dibuja un cuerpo tal cual es.
- **Grupos de volumen**: `juego.volumen("musica", 0.5)`, `"efectos"` y `"voces"`, para el menú de opciones. `reproducir(..., {"grupo": "voces"})`; los diálogos suenan en `"voces"`.
- **Sonido con sitio**: `juego.reproducir_en(sonido, x, y)` suena por la izquierda o por la derecha según dónde se ve ese punto, y más bajo cuanto más lejos queda; `juego.mover_voz(voz, x, y)` lo sigue.
- **Fundidos**: `juego.musica("pelea.ogg", {"fundido": 2})` pasa de una música a otra bajando una mientras sube la otra; `juego.detener(voz, segundos)` apaga poco a poco, y `juego.cambiar_voz(voz, opciones)` cambia el volumen, el lado o el tono de lo que ya suena.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.6.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.6.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.6.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.6.0.vsix` |

## 1.5.1

Un arreglo.

- **`texto()` acepta `"capa"`**, como decía la especificación: en la 1.5.0 daba «no conozco la opción 'capa'».

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.5.1-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.5.1-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.5.1.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.5.1.vsix` |

## 1.5.0

Gráficos y texto en pantalla. Nada de lo que ya funcionaba cambia.

- **Capas**: con `"capa"` en `dibujar` y `texto`, o tras `juego.capa(n)` para lo demás, lo dibujado sale ordenado al presentar: las capas más altas encima, se dibuje en el orden que se dibuje. Con `"capa": y`, lo que está más abajo en la pantalla tapa a lo de arriba.
- **Cámara con zoom, giro y zona**: `juego.camara(x, y, {"zoom": 2, "giro": 15, "zona": [0, 0, 400, 600]})`. Con dos zonas, pantalla partida. El zoom y el giro van alrededor del centro, así que una cámara que ya seguía al jugador lo sigue igual. `camara_actual()` la guarda y `camara(guardada)` vuelve a ella; `a_mundo(x, y)` y `a_pantalla(x, y)` pasan de la pantalla al mundo y al revés (para saber dónde hace clic el jugador).
- **Texto en una caja**: `juego.texto_caja(t, x, y, ancho, alto)` parte el texto en líneas dentro de la caja; si no cabe, acaba en «...» y devuelve lo que falta, para la página siguiente. `vertical` lo pone arriba, en el centro o abajo.
- **Idiomas**: archivos `idiomas/en.txt` con líneas `Jugar = Play`; `juego.traducir("Jugar")` da la traducción (o el texto tal cual), con `{}` para los valores. `menu()`, `dialogo()` y la pantalla de controles salen traducidos (y `menu()` sigue devolviendo el original). El idioma se elige solo (el del sistema, o el que eligió el jugador con `juego.menu_idiomas()`). La carpeta va dentro al compilar.
- **Tiled**: mapas infinitos (se convierten en uno normal, con los objetos en su sitio) y capas comprimidas con zstd.
- **`archivos.leer`, `existe` y `listar`** encuentran también lo que va dentro de un juego compilado.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.5.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.5.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.5.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.5.0.vsix` |

## 1.4.0

Herramientas. El lenguaje no cambia: todo son comandos nuevos y ayudas del editor.

- **`lince formatear`**: deja el código con el estilo de Lince (sangría de 4 espacios, espacios alrededor de los operadores y tras las comas, `{ así }` en los bloques y `{"así": 1}` en los diccionarios, sin espacios al final ni más de dos líneas en blanco). No cambia dónde se parten las líneas, los textos ni los comentarios, y comprueba que el programa sigue siendo el mismo antes de guardarlo. `--comprobar` para la integración continua y `--mostrar` para un editor. El editor formatea igual, y la extensión de VS Code lo hace al guardar. Los ejemplos, el juego completo y el manual ya tienen el estilo.
- **La ayuda, en los comentarios**: los `#` que van justo encima de una función, clase, método, enumeración o `fijo` son su ayuda. El editor la enseña al pasar el ratón por el nombre (también de lo que viene de otro archivo), y **`lince documentar libreria.lince -o AYUDA.md`** hace con todas una página en Markdown.
- **`lince probar`**: ejecuta los archivos `prueba_*.lince` y `*_prueba.lince`, dice cuáles fallan y con qué, y cuenta la **cobertura**: qué parte de las sentencias del código que usan se ha ejecutado y qué líneas no ha probado ninguna.
- **`lince perfil juego.lince`**: ejecuta el juego y al cerrarlo cuenta en qué se va el tiempo de cada fotograma (tu código, las funciones de los módulos como dibujar, y mostrar el fotograma y esperar), el fotograma más lento y las funciones que más tardan.
- **Paquetes con la versión fija**: `lince instalar https://github.com/usuario/paquete@v1.2` lo instala para el juego (en su carpeta `paquetes/`) y lo apunta en `lince.paquetes` con su versión y su huella. `lince instalar` sin nada más baja exactamente esos en otro ordenador, y no instala uno que haya cambiado desde entonces. `importar "paquete:x"` busca primero los del juego. Sin versión, todo sigue como antes.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.4.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.4.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.4.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.4.0.vsix` |

## 1.3.0

Tipos donde faltaban y avisos sin ejecutar. Nada de lo que ya funcionaba cambia.

- **Variables y campos con tipo**, delante del nombre como en los parámetros: `sea numero vida = 3`, `fijo texto TITULO = "..."`, `sea Arma arma = nulo`, y en una clase `sea numero saldo = 0`. Al ejecutar se comprueba el valor inicial (`ErrorTipo` si no es de ese tipo).
- **`lince comprobar` avisa de descuidos sin ejecutar**, y el editor los enseña subrayados mientras escribes: un nombre que no existe (con «¿Querías decir…?»), algo usado antes de la línea que lo define, una variable que no se usa, código detrás de un `devolver`, un valor del tipo equivocado (también al darle otro valor a una variable con tipo, o al devolver), una llamada con los argumentos que no son, un campo o método que la clase no tiene, lo que no tiene un módulo, un alias o una enumeración (`juego.dibujarr`, `Estado.Volando`) y dar otro valor a un `fijo`. Son avisos: el programa se ejecuta igual.
- **El alias de `importar ... como` vale como tipo**: `x es geo.Punto`, `clase Mia extiende geo.Punto`, `implementa geo.Forma`, `funcion mover(geo.Punto p)` y `sea geo.Punto p = ...`. Antes eran errores de sintaxis.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.3.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.3.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.3.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.3.0.vsix` |

## 1.2.0

La primera versión del camino a la 2.0 (ver `PENDIENTE.md`): lo pequeño que quedó pendiente del lenguaje. Todo lo nuevo antes daba error, así que ningún juego escrito cambia, salvo lo de `ordenar()` (abajo).

- **Textos en orden alfabético con `<`, `>`, `<=` y `>=`**: sin distinguir mayúsculas, cada vocal con tilde junto a la misma sin tilde y la ñ entre la n y la o (`"nube" < "ñu"`, `"Zorro" < "árbol"` es falso).
- **`ordenar()` ordena los textos igual**, que es lo que ya decía la especificación («alfabéticamente»). Hasta ahora los ordenaba por el código de cada letra: las mayúsculas antes que todas las minúsculas y las letras con tilde al final, detrás de la z.
- **Repetir con `*`**: `"ab" * 3` es `"ababab"`, `[0] * 4` es `[0, 0, 0, 0]` (y al revés: `3 * "ab"`). Las listas y diccionarios de dentro salen copiados: `[[0] * 3] * 3` es una rejilla de tres filas distintas.
- **Números como claves de diccionario**: `{1: "oro", 2: "plata"}`, `d[3] = x`. `claves()` y `para cada` las dan como números; `d[1]` y `d["1"]` son claves distintas.
- **`x ?? otro`**: `x`, o `otro` si `x` es `nulo`. **`x?.campo` y `x?.metodo()`**: `nulo` si `x` es `nulo`, en vez de un error.
- **`a_numero(" 3 ")`** acepta espacios alrededor.
- **`texto.decimales(3.5, 2)`** → `"3.50"` y **`texto.miles(12000)`** → `"12.000"` (y `"1.234,5"` con decimales).

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.2.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.2.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.2.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.2.0.vsix` |

## 1.1.0

Dos variables de entorno nuevas para el IDE (lince-motor); no cambian nada de lo que ya hay:

- **`LINCE_JUEGO_ESCENA=nombre`**: el juego empieza en esa escena, como si lo primero que hiciera fuera `juego.cambiar_escena("nombre")` sin fundido (la primera `cambiar_escena()` del programa se salta). Para probar una escena sin recorrer el juego.
- **`LINCE_JUEGO_GRABAR_GUION=ruta.txt`**: apunta las teclas que se pulsan mientras se juega, con el formato de `LINCE_JUEGO_GUION`, para volver a reproducirlas.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.1.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.1.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.1.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.1.0.vsix` |

## 1.0.0

**Lince 1.0: el lenguaje queda congelado.** Desde esta versión, lo que escribas hoy seguirá funcionando: el lenguaje solo se amplía (cosas nuevas que no rompen nada) y los fallos se arreglan. La 1.0 es el compromiso de estabilidad, después de revisar el lenguaje (igualdad por contenido, `ref` que funciona, `val` opcional, vacío es falso), de escribir el manual y la especificación completos, de hacer un juego entero con Lince (`juegos/la_piedra_del_lince`) y de probar el sonido, el teclado, el ratón y los mandos en equipos reales (Linux y Android; Windows se probó con wine y en la CI, aún no en un equipo real).

Qué hay en la 1.0: el lenguaje y su especificación (`ESPECIFICACION.md`); el módulo `juego` con ventana, dibujo, sonido, mandos, pantalla táctil, hojas de sprites, mapas de Tiled, física y menús; `lince compilar`, `repartir` (Linux, Windows, `.apk` y `.aab`), el servidor de lenguaje (`lince lsp`) y el depurador (`lince depurar`, también `--ide`); y la extensión de VS Code.

Trae además lo de la 0.14.0, que no llegó a publicarse por separado (ver su apartado más abajo), y que `pisadas()` y `caja()` también funcionen sin ventana, como `hoja()` (lo pidió el IDE).

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-1.0.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-1.0.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-1.0.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-1.0.0.vsix` |

## 0.14.0

`claves()` y `valores()` en los diccionarios, métodos e índice sobre un texto escrito tal cual, y dos fallos que reventaban el programa.

*La 0.14.0 no llegó a publicarse como versión: sus cambios están en la 1.0.0.*

### El lenguaje

- **`d.claves()` y `d.valores()`**: las claves y los valores de un diccionario, como
  listas y en el orden en que se metieron. Antes `para cada` era la única forma de
  verlas, así que no se podían ordenar, contar ni pasar a otra función:

  ```lince
  para cada texto clave en puntos.claves().ordenar() {
      escribir("{clave}: {puntos[clave]}")
  }
  ```

- **Los métodos y el índice valen sobre un texto escrito tal cual**, no sólo sobre una
  variable, como ya pasaba con una lista (`[3, 1, 2].ordenar()`): `"hola".mayusculas()`,
  `"camión"[4]`, `si "hola mundo".contiene("mundo") { ... }`.

### Arreglado

- **`"x".contiene(5)`, `d.contiene(5)` y `d.eliminar(5)` cerraban el programa**: leían el
  argumento como si fuera un texto fuese lo que fuese. Ahora dan `ErrorTipo`, capturable
  como todo lo demás. Se repasaron con argumentos del tipo equivocado todos los métodos y
  todas las funciones de los módulos: no quedaba ningún otro caso.
- **Una línea que empieza por `[` es otra sentencia**, no un índice de la de arriba. Una
  desestructuración escrita debajo de otra línea se tragaba su final:

  ```lince
  sea otra = a
  [a, b] = [b, a]        # antes: ❌ Esperaba ']' pero encontré ','
  ```

  La rama de la llamada ya exigía que el `(` fuera en la misma línea; a la del índice le
  faltaba la misma comprobación.
- **`lanzar e` dentro de un `capturar` cerraba el programa.** Relanzar el error que acabas
  de capturar es lo natural cuando quieres que suba después de hacer algo, y reventaba: la
  variable del `capturar` se expone como un objeto sin clase (para dar `e.mensaje`,
  `e.tipo`…) y `lanzar` leía esa clase nula. Ahora reconstruye el error con su tipo, su
  mensaje y su línea, así que el `capturar` de fuera lo reconoce por tipo.
- **`elegir` casaba con el caso equivocado si los tipos no coincidían.** Tenía su propia
  comparación, distinta de la de `==`, y cuando el sujeto y el caso eran de tipos distintos
  el resultado se quedaba en un valor que contaba como verdadero:

  ```lince
  elegir "a" {
      caso 1   { ... }      # antes entraba aquí
      caso "a" { ... }
  }
  ```

  Ahora usa la misma igualdad que `==`, así que además compara listas y diccionarios por lo
  que tienen, y `nulo` con `nulo`.

### Repaso de la especificación

Leída entera contra el código, antes de congelarla en la 1.0. Además de los dos fallos de
arriba, se corrigieron cosas que el documento decía y no eran ciertas:

- Decía que `y` y `o` no valen como nombres y que **`sea [x, y] = pos` no funciona**. Sí
  funciona desde la 0.11.0, y es justo lo natural en un juego.
- Decía que las clases de una librería no se pueden instanciar por el alias de
  `importar ... como`. Sí se puede; el límite real es que el alias no vale donde se espera
  un *tipo* (`x es geo.Punto`, `extiende geo.Punto`).
- Decía que un campo con el mismo nombre que una propiedad «gana». Depende: uno declarado
  con `sea v` tapa a la propiedad, pero un `mi.v = ...` llama a su `fijar`.
- No decía que un `intentar` necesita al menos un `capturar` (`finalmente` solo no basta).

## 0.13.0

Lo que pidió el IDE (lince-motor) para las hojas de sprites: `"origen"` en `hoja()` y poder prepararlas sin ventana.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.13.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.13.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.13.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.13.0.vsix` |

### Cambios

- **`hoja()` devuelve `"origen"`**: una lista con el `[x, y, ancho, alto]` de cada cuadro en la imagen
  original, también con `quitar` y con `escala`. Con la hoja «sola» dice dónde estaba cada figura.
- **`hoja()`, `imagen()` y `guardar_imagen()` funcionan sin ventana** (sin `juego.abrir()`): no hace
  falta SDL2 ni pantalla para preparar imágenes; luego se pueden dibujar cuando se abre la ventana.
- Documentado qué cuenta `quitar`: `"cuadros"`, `"columnas"`, `"filas"` y `"por_fila"` son los cuadros
  que quedan; la imagen guardada conserva la rejilla entera.
- **Windows, servidor de lenguaje:** un `file:///C:/juego/x.lince` ya no se convierte en `/C:/juego/x.lince`.

## 0.12.0

La revisión del lenguaje antes de la 1.0 (igualdad por contenido, `ref` que funciona, `val` opcional, vacío es falso), `examples/probar_equipo` para probar el equipo de verdad, y lo que pedía el IDE: `lince depurar --ide`, el depurador que sigue a los ficheros importados, errores con su fichero y columna, e ir a la definición en lo importado.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.12.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.12.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.12.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.12.0.vsix` |

- **`examples/probar_equipo`**: un programa para comprobar en un ordenador o un móvil
  de verdad el teclado (también la ñ y las tildes), el ratón, los mandos, el sonido y
  la pantalla táctil, con una lista de comprobación en su `LEEME.md`.
- `dentro()` acepta el punto como una lista `[x, y]`, como la que da `raton()`:
  `juego.dentro(juego.raton(), boton)`.

### Para los editores y el IDE

- **Lo que escribe `escribir` sale en el momento**, en orden con los errores, aunque la salida
  no sea una terminal (antes se quedaba en el búfer hasta el final cuando la leía otro
  programa, como un IDE).
- **Los errores de un fichero importado dicen de cuál son**: `❌ ErrorTipo en línea 3 de
  libs/enemigos.lince: ...`, también los de sintaxis. El error capturado trae `e.archivo`.
- Un `lanzar` sin capturar dice su línea (antes, solo el mensaje).
- **`lince depurar --ide`**: el depurador para un IDE, con eventos y respuestas en JSON
  (`@lince {...}`, una por línea), rutas relativas al principal, parada antes de un error
  sin capturar y `pausa` mientras el programa corre. Detalle en `ESPECIFICACION.md`.
- **`lince depurar --ide` sale al acabar el programa**, aunque quien lo lanzó siga con la entrada abierta (antes se quedaba esperando a que la cerrara).
- **`lince compilar` y `lince repartir`**: su cabecera sale antes del error también cuando la salida va por una tubería.
- **Una letra con tilde ya no se parte** en el aviso «Encontré el carácter…»: `'é'`, no `'�'`.
- **El servidor de lenguaje (LSP) subraya solo lo que falla**: los errores de sintaxis traen su columna (cuando `lince` se lanza con la variable `LINCE_COLUMNAS`, que el propio servidor pone; el mensaje en la terminal no cambia). **Ir a la definición** salta también a los archivos que se importan (`importar "./x"`, también con `como alias` y los que a su vez importan).
- **El depurador sigue a las funciones de los ficheros importados**: paso a paso entra en
  `libs/util.lince` y muestra su línea, `b libs/util.lince:2` para ahí, y `bt` y `v n` dicen
  de qué fichero es cada marco (antes decía siempre el principal).

### Revisión del lenguaje antes de la 1.0

Cosas que, una vez congelado el lenguaje, ya no se podrían cambiar:

- **`==` compara listas y diccionarios por lo que tienen**: `[1, 2] == [1, 2]` es verdadero
  (antes, falso: una lista ni siquiera era igual a sí misma). `contiene()` y `posicion()`
  también. **Arreglado:** `posicion()` daba por iguales todas las listas, diccionarios y
  objetos, así que `enemigos.posicion(e)` daba siempre 0.
- **`ref` funciona**: lo que valga el parámetro al acabar la función pasa a la variable que
  se le dio (`intercambiar(ref a, ref b)`). Antes `ref` hacía lo mismo que `val`.
- **`val` es opcional**: `funcion doble(numero x)` es lo mismo que `funcion doble(val numero x)`.
- En un `si`, **una lista, un diccionario o unos bytes vacíos cuentan como falso**, como `""`
  y `0` (antes, verdadero).
- **Arreglado:** `x % 0` da `ErrorMatematico`, como `x / 0` (antes daba `nan`).

## 0.11.0

`y` y `o` como nombres (para las coordenadas de un juego), `lista + lista`, `a_texto()` de cualquier valor, y en el móvil el botón «atrás» como Esc y los diálogos lejos del mando de la pantalla.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.11.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.11.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.11.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.11.0.vsix` |

### El lenguaje

- **`y` y `o` ya se pueden usar como nombres.** Solo son el operador entre dos valores; en
  cualquier otro sitio son una variable más, así que en un juego se puede escribir
  `sea y = 10` y `si x > 0 y y > 0`. Lo que ya estaba escrito sigue igual.
- `lista + lista` da una lista nueva con las dos seguidas (también `lista += [...]`).
- `a_texto()` convierte también listas, diccionarios y lo demás, como lo escribe `escribir`
  (antes daba error).

### En el móvil

Salió probando La Piedra del Lince en el emulador de Android 16:

- **El botón «atrás» cuenta como Esc**: abre la pausa, vuelve en un menú o sale, según lo que
  haga el juego con Esc (antes cerraba el juego siempre). Y desde Android 16 ni siquiera le
  llegaba al juego: el sistema cerraba la app.
- Mientras se ve el mando de la pantalla, los diálogos van arriba, porque abajo los tapaban
  la palanca y los botones (si el juego dice `arriba`, manda lo que diga).

## 0.10.0

Un juego completo hecho con Lince (La Piedra del Lince), la revisión del módulo `juego` antes de la 1.0 y generadores en `mapear`, `filtrar` y `reducir`.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.10.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.10.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.10.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.10.0.vsix` |

### El lenguaje

- `mapear`, `filtrar` y `reducir` aceptan también generadores (`filtrar(rango(10), ...)`) y bytes.

### Revisión del módulo `juego` antes de la 1.0

Cambios que pueden obligar a tocar un juego:

- `juego.pitido(frecuencia, segundos)` y `tiempo.esperar(segundos)` van en **segundos**, como todo lo demás (antes, milisegundos): `pitido(440, 100)` pasa a `pitido(440, 0.1)`.
- El tamaño del mando táctil es `"tamaño"` (antes `"tamano"`), como en las partículas, que ya no aceptan `"tamano"`.
- **Toda opción mal escrita da error**, también en `dibujar`, `caja` y `mapa`, que antes la ignoraban, y siempre con el mismo mensaje: `no conozco la opción 'x' (hay ...)`.
- **Los errores del módulo, con su tipo:** `ErrorTipo`, `ErrorArgumento` (un valor o una opción que no valen) y `ErrorJuego` (la ventana sin abrir, un archivo...). Si capturabas `Error`, captura `error` (todos) o el tipo concreto.
- Los menús, diálogos y controles hablan de «opciones», como el resto: `menu(textos[, opciones])`.

Cosas nuevas:

- `juego.boton_soltado()` (mando) y `juego.boton_raton_soltado()`, como `tecla_soltada()`.
- `colision_circulos` y `colision_circulo_rect` aceptan círculos como `[x, y, radio]`.

### Un juego completo: La Piedra del Lince

`juegos/la_piedra_del_lince` es una aventura entera hecha con Lince: un pueblo, un bosque
y una fortaleza (mapas de Tiled), diálogos, tienda, cofres, cuatro clases de enemigos, un
jefe, partida guardada, pausa con controles y créditos. Los gráficos, la música y los
sonidos son de terceros con licencias libres (Kenney, OpenGameArt). Al hacerlo salieron:

- **Arreglado:** los menús y los diálogos no hacían caso a la palanca ni a la cruceta del
  mando de la pantalla del móvil (ni a `mando_virtual`): se leían antes de sumarlo. Ahora
  se leen después.
- El `retrato` de un diálogo puede ser un cuadro de una hoja: `[hoja, cuadro]`.
- `colision`, `colision_circulo_rect` y `dentro` aceptan como rectángulo un diccionario con
  `x`, `y`, `ancho` y `alto` (lo que mueve `mover_en_mapa`): `juego.colision(yo, enemigo)`.

## 0.9.0

Mapas de Tiled, física sencilla, controles a gusto del jugador y un manual completo.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.9.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.9.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.9.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.9.0.vsix` |

### Mapas de Tiled

- `juego.mapa_tiled("nivel.tmx")` lee los mapas hechos con [Tiled](https://www.mapeditor.org): `.tmx` y `.tmj`, con sus tilesets (`.tsx`, `.tsj`), capas en CSV o base64 (con zlib o gzip), objetos y propiedades. Da un mapa de Lince normal, así que `mover_en_mapa`, `camino` y las demás funciones sirven igual.
- `juego.dibujar_tiled(mapa[, capas])` lo dibuja con los tiles animados, volteados y girados, la opacidad, el desplazamiento y el paralaje de cada capa.
- Lo sólido y las plataformas se marcan en Tiled: una capa «Colisiones» o la propiedad `solido` en una capa o en un tile.
- `lince compilar` y `lince repartir` meten dentro el mapa, sus tilesets y sus imágenes.

### Física sencilla

- `juego.fisica`, `juego.cuerpo` y `juego.avanzar_fisica`: cuerpos con gravedad, masa, rebote y fricción que chocan entre ellos y con el mapa, plataformas y ascensores que llevan lo que tienen encima, y sensores (`juego.tocando`) para monedas y zonas. Está escrita en Lince.
- Ejemplo nuevo: `examples/13_fisica.lince`.

### Documentación

- Una página nueva para el módulo `juego` ([arreina.github.io/lince/juego.html](https://arreina.github.io/lince/juego.html)), con un ejemplo para cada tema y la captura real de lo que dibuja.
- El manual del lenguaje, completo: las funciones que ya vienen, los módulos `matematica`, `texto`, `json`, `bytes` y `bits`, y las herramientas (compilar, depurar, el REPL, paquetes y editores).

### Más seguro

- `make fuzz` prueba los lectores (JSON, Tiled, imágenes, OGG y el de Lince) con miles de archivos estropeados al azar, también en la CI. Encontró y se arreglaron fallos en el lector de JSON y en el de OGG, que con un archivo estropeado podía cerrar el juego.

### Controles a gusto

- `juego.menu_controles()` deja al jugador cambiar las teclas y botones de cada acción. Lo cambiado se guarda y se aplica solo la próxima vez, sin que el juego haga nada más.
- `juego.restablecer_controles()` y `juego.entrada_pulsada()` (lo que se acaba de pulsar, para hacer un menú propio).
- La aventura (`examples/12_aventura.lince`) tiene «Controles» en la pausa.
- `juego.cargar()` ya no crea la carpeta de las partidas si no existe.

## 0.8.0

Publicar en Google Play, partidas guardadas, y menús y diálogos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.8.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.8.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usan `lince repartir --android` y `--aab` (ya va dentro de los dos anteriores) |
| `lince-language-0.8.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.8.0.vsix` |

### Google Play

- `lince repartir juego.lince --aab` hace el `.aab` firmado que pide Google Play, sin Java ni el SDK de Android. La plantilla de Android de esta versión lleva lo necesario para hacerlo (la de la 0.7.0 no sirve para el `.aab`).
- `--version N` pone el número de versión del `.apk` o del `.aab`. Cada versión nueva lleva un número mayor.
- Los juegos para Android apuntan a Android 16 (API 36) y sus bibliotecas sirven en móviles con páginas de memoria de 16 KB, como pide Google Play.

### Partidas guardadas

- `juego.guardar("partida", datos)`, `juego.cargar("partida"[, por_defecto])` y `juego.olvidar("partida")` guardan récords, opciones y avances en la carpeta de datos del usuario (también en Android). Con un diccionario por defecto, las opciones nuevas de una versión posterior del juego toman su valor solas.
- La serpiente (`examples/02_serpiente.lince`) guarda el récord.
- `json` se ha rehecho: textos de cualquier largo, `\u00f1` y emojis, decimales que se leen iguales, claves con comillas, `json.texto(valor, verdadero)` en varias líneas y un error si el texto no es JSON válido.

### Menús y diálogos

- `juego.menu(["Jugar", "Salir"])` dibuja un menú y devuelve la opción elegida. Se maneja con teclado, mando, ratón o dedo, y tiene `atras` para las pausas.
- `juego.dialogo(paginas)` abre una caja de diálogo con el texto saliendo letra a letra, quién habla, un retrato y respuestas para elegir (`juego.respuesta()`). Las páginas largas se parten solas.
- Están escritos en Lince, en la biblioteca del módulo `juego`.
- Ejemplo nuevo: `examples/12_aventura.lince`.

## 0.7.0

La primera versión publicada. Lince pasa a ser un lenguaje para hacer videojuegos.

### Descargas

| Archivo | Qué es |
|---|---|
| `lince-0.7.0-linux.tar.gz` | Lince para Linux (x86_64). Para abrir ventanas hace falta SDL2: `sudo apt install libsdl2-2.0-0` |
| `lince-0.7.0-windows.zip` | Lince para Windows (x86_64), con SDL2 dentro |
| `lince-android.apk` | La plantilla de Android que usa `lince repartir --android` (ya va dentro de los dos anteriores) |
| `lince-language-0.7.0.vsix` | La extensión de VS Code: `code --install-extension lince-language-0.7.0.vsix` |

Se descomprime y se usa: `lince examples/01_pong.lince`.

### Videojuegos

- El módulo `juego`: ventana, dibujo, texto con fuentes `.ttf`, imágenes y hojas de sprites, sonido (WAV, OGG en streaming y efectos de 8 bits generados), teclado, ratón, mandos, cámara y mapas de casillas con caminos.
- Acciones que juntan teclado, ratón, mando y pantalla táctil, con combos, `mantenida` y `pulsaciones`.
- Animador, escenas con fundido, partículas y curvas. Están escritos en Lince, dentro del ejecutable.
- Recarga en caliente: al guardar un cambio, el juego sigue con el código nuevo y sin perder el estado.
- `lince nuevo mi_juego` crea un juego pequeño y completo para empezar a cambiarlo.
- Siete minijuegos en `examples/` y el tutorial [«Tu primer juego»](https://arreina.github.io/lince/tutorial.html).

### El lenguaje

- Tareas: `tarea parpadear() { ... esperar(0.5) ... }` es código que espera sin parar el juego.
- Generadores que se pueden guardar en una variable.
- Enumeraciones con valor propio, que se pueden recorrer, y avisos cuando a un `elegir` le falta algún caso.
- `romper`, `continuar`, `+=`, `++` (también `mi.vidas--`), `sea [a, b] = lista` y llamadas a cualquier expresión que dé una función.
- Clases con visibilidad, estáticos, abstractas, propiedades y operadores.

### Compartir un juego

- `lince compilar` hace un ejecutable con el juego dentro.
- `lince repartir` hace una carpeta y un `.zip` con el juego, sus imágenes y sonidos, y SDL2, para Linux o Windows.
- `lince repartir --android` hace el `.apk` para instalarlo en un móvil Android, sin Java ni el SDK de Android. Lleva un mando en la pantalla que sale solo, usa los mandos que se conecten (por cable o Bluetooth) y tiene vibración e inclinación.

### Herramientas

- Servidor de lenguaje (`lince lsp`) y extensión de VS Code, con avisos, autocompletado e ir a la definición.
- Depurador paso a paso (`lince depurar`).
- `lince version`.

Funciona en Linux y en Windows. macOS no está soportado.
