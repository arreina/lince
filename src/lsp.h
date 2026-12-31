/*
 * 🐆 Lince — lsp.h
 * Servidor de lenguaje (Language Server Protocol) por stdin/stdout:
 * 'lince lsp'. Lo usa cualquier editor con soporte LSP.
 */
#ifndef LINCE_LSP_H
#define LINCE_LSP_H

#include <stddef.h>
#include "parser.h"

/* Atiende peticiones hasta 'exit' o fin de la entrada. Devuelve el código de salida. */
int lsp_servir(void);

/* Parsea 'texto' sin ejecutarlo. Devuelve 0 si es correcto; si no, 1 y deja
   en *linea y en 'mensaje' lo que dijo el parser. Se hace en un proceso hijo:
   el parser termina el proceso al primer error. */
/* Léxico + sintaxis de un texto; si hay un error, termina el proceso con él. */
void lsp_analizar(const char *texto);
/* Los avisos de un texto que ya se sabe que está bien escrito, uno a uno */
Nodo *lsp_avisos(const char *texto, void (*avisar)(int linea, const char *mensaje));
/* El archivo de lo que se analiza, para seguir sus 'importar "./x"' */
void lsp_fijar_ruta(const char *ruta);
/* Apunta en 'p' las enumeraciones de los archivos que importa 'texto' (que
   está en 'ruta'), para el aviso de un 'elegir' incompleto */
void lsp_conocer_importados(Parser *p, const char *texto, const char *ruta);

int lsp_comprobar_texto(const char *texto, int *linea, char *mensaje, size_t max);
/* Solo la sintaxis, sin avisos ni mirar lo que importa; con la columna (desde 0,
   en UTF-16 como el editor) y el ancho de lo que falla, o columna -1 */
int lsp_comprobar_sintaxis(const char *texto, int *linea, int *columna, int *ancho, char *mensaje, size_t max);

#endif
