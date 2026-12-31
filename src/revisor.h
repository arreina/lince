/*
 * 🐆 Lince — revisor.h
 * Revisa un programa sin ejecutarlo y avisa de lo que casi seguro es un
 * descuido: un nombre que no existe (una errata), una variable que no se usa,
 * código que no se ejecuta nunca, un valor del tipo equivocado, una llamada
 * con los argumentos que no son o un campo que la clase no tiene.
 *
 * Son avisos, no errores: el programa se ejecuta igual. Los da
 * 'lince comprobar' y, con él, el editor (LSP).
 */
#ifndef LINCE_REVISOR_H
#define LINCE_REVISOR_H

#include "parser.h"

/* 'ruta' es el archivo de 'programa' (para seguir sus 'importar "./x"'), o NULL */
void revisar(Nodo *programa, const char *ruta, void (*avisar)(int linea, const char *mensaje));

/* Recorre el árbol entero: 'visita' recibe cada nodo antes que sus hijos.
   Devuelve 0 si es tan hondo que se quedó algo sin ver. */
int revisor_recorrer(Nodo *programa, void (*visita)(Nodo *n, void *ctx), void *ctx);

/* ¿'importar "nombre"' hecho desde el archivo 'desde' no va a encontrar lo que
   importa? 1 y por qué en 'msg'; 0 si está. */
int revisor_import_roto(const char *nombre, const char *desde, char *msg, size_t max);
/* revisar() no avisa de los 'importar' rotos: ya los cuenta 'lince comprobar', como errores */
void revisor_callar_imports(int si);

#endif
