/*
 * 🐆 Lince — steam.h
 * La parte en C del módulo 'steam': logros, estadísticas y marcadores con la
 * biblioteca de Steamworks, que se carga al usarla (ver steam.c).
 */
#ifndef LINCE_STEAM_H
#define LINCE_STEAM_H
#include <stddef.h>

/* Las órdenes, todas por el mismo sitio: cada una recibe textos y números y deja
   su respuesta en 'salida' (texto). 0 si no hay Steam o no se pudo. */
int  steam_orden(const char *orden, const char *a, const char *b, double n, double m, char *salida, size_t max);
void steam_vuelta(void);               /* en cada fotograma, si Steam está en marcha */
/* El nombre de la biblioteca de Steamworks de un sistema ("windows", "linux",
   "mac") y dónde está dentro del SDK */
const char *steam_biblioteca(const char *sistema, const char **en_sdk);

#endif
