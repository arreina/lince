# Código de terceros

Código ajeno incluido tal cual en el repositorio, para que Lince siga sin
dependencias para compilar.

| Archivo | Qué es | Versión | Licencia |
|---------|--------|---------|----------|
| `stb_vorbis.c` | Decodificador de Ogg Vorbis de Sean Barrett ([nothings/stb](https://github.com/nothings/stb)) | 1.22 | Dominio público o MIT (a elegir) |
| `stb_image.h` | Lector de PNG, JPG, BMP, GIF y TGA, del mismo autor y repositorio | 2.30 | Dominio público o MIT (a elegir) |
| `pl_mpeg.h` | Lector de vídeo MPEG-1 y sonido MP2 de Dominic Szablewski ([phoboslab/pl_mpeg](https://github.com/phoboslab/pl_mpeg)) | enero de 2027 | MIT |
| `stb_truetype.h` | Fuentes TrueType y OpenType (`.ttf`, `.otf`), del mismo autor y repositorio | 1.26 | Dominio público o MIT (a elegir) |

Lince los usa a través de `src/ogg.c` (sonidos y música `.ogg` con
`juego.sonido()`), `src/video.c` (vídeos con `juego.video`), `src/imagen.c` (imágenes con `juego.imagen()`) y
`src/letra.c` (fuentes con `juego.fuente()`). Para
actualizarlos, se sustituye el archivo por la nueva versión. Lo que se ha
tocado va marcado con «Lince:»: en `pl_mpeg.h`, dos comprobaciones para que un
vídeo estropeado no lea fuera de la memoria.
