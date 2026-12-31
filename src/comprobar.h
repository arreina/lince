/*
 * 🐆 Lince — comprobar.h
 * 'lince comprobar [--estricto] [--json] juego.lince': si el programa está bien
 * escrito, él y todo lo que importa, y los avisos del revisor.
 */
#ifndef LINCE_COMPROBAR_H
#define LINCE_COMPROBAR_H

/* Lo que va detrás de 'lince comprobar'. Devuelve el código de salida:
   0 si puede arrancar (y, con --estricto, sin avisos); 1 si no. */
int comprobar_ejecutar(int argc, char *argv[]);

#endif
