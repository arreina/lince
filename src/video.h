/*
 * 🐆 Lince — video.h
 * Vídeos .mpg (MPEG-1 con sonido MP2) para el módulo juego, con pl_mpeg
 * (src/terceros). Sin SDL: da los fotogramas y el sonido ya descomprimidos.
 */
#ifndef LINCE_VIDEO_H
#define LINCE_VIDEO_H

#include <stddef.h>

typedef struct Video Video;

/* Se queda con 'bytes' (los libera video_cerrar), también si falla (NULL). */
Video *video_abrir(unsigned char *bytes, size_t largo, int *ancho, int *alto, double *duracion);
/* Lleva el vídeo hasta el segundo t y, si hay un fotograma nuevo, lo escribe en
   rgba (ancho × alto × 4). 1: fotograma nuevo; 0: el de antes; -1: se acabó.
   Para ir hacia atrás, video_rebobinar. */
int    video_hasta(Video *v, double t, unsigned char *rgba);
void   video_rebobinar(Video *v);
/* Todo el sonido, en estéreo de 16 bits (liberar con free); NULL si no lleva */
short *video_sonido(Video *v, int *frecuencia, int *muestras);
void   video_cerrar(Video *v);

#endif /* LINCE_VIDEO_H */
