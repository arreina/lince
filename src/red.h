/*
 * 🐆 Lince — red.h
 * El módulo 'red': partidas entre varios aparatos. Uno la crea y los demás se
 * unen; lo que se envía pasa por el que la creó. Son conexiones TCP que no
 * bloquean el juego: todo se atiende al llamar a cualquier función del módulo.
 */
#ifndef LINCE_RED_H
#define LINCE_RED_H

#include "interprete.h"
void cargar_red(Entorno *entorno);

#endif
