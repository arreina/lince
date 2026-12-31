/*
 * 🐆 Lince — permisos.h
 * Qué puede tocar un paquete fuera del juego, mirando su código sin ejecutarlo:
 * lanzar programas, leer y escribir archivos, las variables de entorno, los
 * anuncios, las compras y la red. 'lince instalar' lo dice antes de instalarlo y lo
 * apunta en lince.paquetes.
 *
 * Es para decidir con conocimiento, no una jaula: al ejecutarse, un paquete
 * puede hacer lo mismo que el resto del juego.
 */
#ifndef LINCE_PERMISOS_H
#define LINCE_PERMISOS_H

#include <stddef.h>

#define PERMISO_PROGRAMAS 1
#define PERMISO_ARCHIVOS  2
#define PERMISO_ENTORNO   4
#define PERMISO_ANUNCIOS  8
#define PERMISO_COMPRAS   16
#define PERMISO_RED       32
#define PERMISO_TODOS     63
#define PERMISOS          6

typedef struct {
    int  permisos;            /* PERMISO_* */
    char porque[PERMISOS][160];      /* de cada uno: dónde se ve ("línea 4: sistema.ejecutar") */
    char otros[8][128];       /* lo que importa de fuera: "paquete:x", "./x" */
    int  notros;
} Permisos;

/* 'codigo' tiene que estar bien escrito (un error de sintaxis termina el proceso) */
void permisos_de(const char *codigo, Permisos *p);
/* "archivos,programas" o "ninguno", y al revés (-1 si no se entiende) */
void permisos_a_texto(int permisos, char *out, size_t max);
int  permisos_de_texto(const char *texto);
/* Lo cuenta por la salida, para quien va a decidir */
void permisos_contar(const Permisos *p);

#endif
