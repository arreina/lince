/*
 * 🐆 Lince — permisos.c
 * Qué puede tocar un paquete fuera del juego (ver permisos.h).
 *
 * Se mira cada uso de los módulos por su nombre. 'sistema.pid()' no necesita
 * nada; 'sistema.ejecutar()' sí. Si el módulo se usa de otra forma (se guarda
 * en una variable, se pasa a una función...) no se sabe para qué, y cuenta
 * como si usara todo lo suyo: mejor pedir de más que callar.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "permisos.h"
#include "revisor.h"
#include "lexer.h"
#include "parser.h"

static const char *const NOMBRES[PERMISOS] = { "programas", "archivos", "entorno", "anuncios", "compras", "red" };
static const char *const QUE_ES[PERMISOS] = {
    "ejecutar programas de tu ordenador",
    "leer, escribir o borrar archivos",
    "leer o cambiar las variables de entorno",
    "enseñar anuncios",
    "hacer compras",
    "conectarse con otros aparatos por la red",
};

/* Las funciones que piden algo; las que no están aquí no piden nada */
static const struct { const char *modulo, *funcion; int permiso; } PIDEN[] = {
    {"sistema", "ejecutar", PERMISO_PROGRAMAS}, {"sistema", "proceso", PERMISO_PROGRAMAS},
    {"sistema", "entorno", PERMISO_ENTORNO},    {"sistema", "establecer_entorno", PERMISO_ENTORNO},
    {"bytes", "leer", PERMISO_ARCHIVOS},        {"bytes", "escribir", PERMISO_ARCHIVOS},
    {"juego", "jugar", PERMISO_PROGRAMAS},      {"juego", "igual_que_antes", PERMISO_ARCHIVOS},
    {"juego", "captura", PERMISO_ARCHIVOS},     {"juego", "guardar_imagen", PERMISO_ARCHIVOS},
    {"juego", "guardar_sonido", PERMISO_ARCHIVOS},
};
/* Los módulos que importan aquí, y todo lo que puede pedir cada uno. En los que
   son 'enteros', cualquier función suya cuenta. */
static const struct { const char *nombre; int todo, entero; } MODULOS[] = {
    {"sistema", PERMISO_PROGRAMAS | PERMISO_ENTORNO, 0}, {"bytes", PERMISO_ARCHIVOS, 0},
    {"juego", PERMISO_PROGRAMAS | PERMISO_ARCHIVOS, 0},  {"archivos", PERMISO_ARCHIVOS, 1},
    {"anuncios", PERMISO_ANUNCIOS, 1},                   {"compras", PERMISO_COMPRAS, 1},
    {"red", PERMISO_RED, 1},
};
#define NMODULOS (int)(sizeof MODULOS / sizeof MODULOS[0])

typedef struct {
    Permisos *p;
    char    (*alias)[2][128];   /* 'importar "sistema" como s': s → sistema */
    int       nalias;
    Nodo    **vistos;           /* los 'sistema' de 'sistema.x', ya contados con su función */
    int       nvistos;
} Busca;

static int modulo_de(Busca *b, const char *nombre) {
    for (int i = 0; i < b->nalias; i++) if (!strcmp(b->alias[i][0], nombre)) nombre = b->alias[i][1];
    for (int i = 0; i < NMODULOS; i++) if (!strcmp(MODULOS[i].nombre, nombre)) return i;
    return -1;
}

static void pide(Busca *b, int permiso, int linea, const char *modulo, const char *funcion) {
    for (int i = 0; i < PERMISOS; i++) {
        if (!(permiso & (1 << i)) || (b->p->permisos & (1 << i))) continue;
        b->p->permisos |= 1 << i;
        snprintf(b->p->porque[i], sizeof b->p->porque[i], "línea %d: %.60s%s%.60s", linea, modulo, funcion ? "." : "", funcion ? funcion : "");
    }
}

static void miembro(Busca *b, Nodo *objeto, const char *funcion, int linea) {
    if (!objeto || objeto->tipo != NODO_IDENTIFICADOR) return;
    int m = modulo_de(b, objeto->identificador);
    if (m < 0) return;
    b->vistos = realloc(b->vistos, sizeof(Nodo *) * (size_t)(b->nvistos + 1));
    b->vistos[b->nvistos++] = objeto;
    if (MODULOS[m].entero || funcion[0] == '_') { pide(b, MODULOS[m].todo, linea, MODULOS[m].nombre, funcion); return; }
    for (size_t i = 0; i < sizeof PIDEN / sizeof PIDEN[0]; i++)
        if (!strcmp(PIDEN[i].modulo, MODULOS[m].nombre) && !strcmp(PIDEN[i].funcion, funcion))
            pide(b, PIDEN[i].permiso, linea, PIDEN[i].modulo, funcion);
}

static void imports(Nodo *n, void *ctx) {
    Busca *b = ctx;
    if (n->tipo != NODO_IMPORTAR) return;
    const char *nom = n->importar.nombre;
    if (!strncmp(nom, "paquete:", 8) || !strncmp(nom, "./", 2) || !strncmp(nom, "../", 3)) {
        for (int i = 0; i < b->p->notros; i++) if (!strcmp(b->p->otros[i], nom)) return;
        if (b->p->notros < 8) snprintf(b->p->otros[b->p->notros++], sizeof b->p->otros[0], "%s", nom);
    } else if (n->importar.alias) {
        b->alias = realloc(b->alias, sizeof(b->alias[0]) * (size_t)(b->nalias + 1));
        snprintf(b->alias[b->nalias][0], 128, "%s", n->importar.alias);
        snprintf(b->alias[b->nalias++][1], 128, "%s", nom);
    }
}

static void usos(Nodo *n, void *ctx) {
    Busca *b = ctx;
    if (n->tipo == NODO_METODO) miembro(b, n->metodo.objeto, n->metodo.metodo, n->linea);
    else if (n->tipo == NODO_ACCESO) miembro(b, n->acceso.objeto, n->acceso.campo, n->linea);
    else if (n->tipo == NODO_IDENTIFICADOR) {
        for (int i = b->nvistos - 1; i >= 0; i--) if (b->vistos[i] == n) return;
        int m = modulo_de(b, n->identificador);
        if (m >= 0) pide(b, MODULOS[m].todo, n->linea, MODULOS[m].nombre, NULL);
    }
}

void permisos_de(const char *codigo, Permisos *p) {
    memset(p, 0, sizeof *p);
    Busca b;
    memset(&b, 0, sizeof b);
    b.p = p;
    Lexer *l = lexer_crear(codigo);
    int n = 0;
    Token *t = lexer_tokenizar(l, &n);
    Parser *ps = parser_crear(t, n);
    Nodo *programa = parser_parsear(ps);
    if (!revisor_recorrer(programa, imports, &b) || !revisor_recorrer(programa, usos, &b))
        pide(&b, PERMISO_TODOS, 1, "código demasiado enrevesado para mirarlo", NULL);
    nodo_destruir(programa);
    parser_destruir(ps);
    lexer_destruir(l);
    free(b.alias);
    free(b.vistos);
}

void permisos_a_texto(int permisos, char *out, size_t max) {
    out[0] = '\0';
    for (int i = 0; i < PERMISOS; i++) {
        if (!(permisos & (1 << i))) continue;
        size_t l = strlen(out);
        snprintf(out + l, max - l, "%s%s", l ? "," : "", NOMBRES[i]);
    }
    if (!out[0]) snprintf(out, max, "ninguno");
}

int permisos_de_texto(const char *texto) {
    if (!strcmp(texto, "ninguno")) return 0;
    int r = 0;
    while (*texto) {
        size_t l = strcspn(texto, ",");
        int k = 0;
        while (k < PERMISOS && (strlen(NOMBRES[k]) != l || strncmp(NOMBRES[k], texto, l) != 0)) k++;
        if (k == PERMISOS) return -1;
        r |= 1 << k;
        texto += l;
        if (*texto == ',') texto++;
    }
    return r ? r : -1;
}

/* El nombre lo escribe el autor del paquete: sin saltos de línea ni códigos de la
   terminal, que podrían tapar o falsear lo que se está preguntando */
static void escribir_seguro(const char *s) {
    for (; *s; s++) putchar((unsigned char)*s < 0x20 || *s == 0x7f ? '?' : *s);
}

void permisos_contar(const Permisos *p) {
    if (!p->permisos) printf("   Permisos: ninguno especial (no toca nada fuera del juego)\n");
    else {
        printf("   ⚠️  Este paquete puede:\n");
        for (int i = 0; i < PERMISOS; i++)
            if (p->permisos & (1 << i)) printf("      - %s   (%s)\n", QUE_ES[i], p->porque[i]);
    }
    for (int i = 0; i < p->notros; i++)
    {
        printf("   Usa además '");
        escribir_seguro(p->otros[i]);
        printf("', que va aparte: esto no dice lo que hace.\n");
    }
}
