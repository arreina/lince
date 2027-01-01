/*
 * 🐆 Lince — web.h
 * Lo que un juego necesita del navegador (ver web.c).
 */
#ifndef LINCE_WEB_H
#define LINCE_WEB_H
#ifdef __EMSCRIPTEN__
int   web_preparar(void);               /* carga /juego.paq; 1 si va bien */
void  web_acabar(int codigo);           /* cierra el programa: la página enseña «Volver a jugar» */
int   web_pila_llena(void);             /* ¿queda poca pila? (la del navegador es de 1 MB) */
void *web_sdl(const char *nombre);      /* una función de SDL2, que va dentro */
void  web_fotograma(double desde);      /* cede el turno hasta el siguiente fotograma */
void  web_ajustar(void);                /* la ventana, al tamaño que le da la página */
int   web_tactil(void);
void  web_teclado(int si);              /* el teclado de la pantalla del móvil */
extern unsigned char web_pulsadas[512]; /* teclas que llegan de la página (fotogramas que quedan) */
void  web_vibrar(int ms);
int   web_conexion(void);
const char *web_partidas(void);         /* la carpeta donde se guardan */
void  web_guardar(void);                /* que lo escrito en ella quede en el navegador */
#endif
#endif
