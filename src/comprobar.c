/*
 * 🐆 Lince — comprobar.c
 * 'lince comprobar' (ver comprobar.h).
 *
 * Un error es lo que impide que el programa arranque: la sintaxis, suya o de un
 * archivo que importa, o un 'importar' que no encuentra lo que busca. Lo demás
 * son avisos. De lo importado solo se mira la sintaxis: sus avisos se ven al
 * comprobar cada archivo, porque uno suelto puede usar cosas de quien lo importa.
 * También mira los guiones del módulo historia (.historia), sueltos o los que
 * carga el programa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comprobar.h"
#include "interprete.h"
#include "paquetes.h"
#include "revisor.h"
#include "lsp.h"
#include "lexer.h"
#include "parser.h"

typedef struct { char *archivo, *mensaje; int linea, columna, ancho, error; } Problema;

static Problema *_ps;
static int _nps;
static const char *_archivo;          /* el que se comprueba */

static void apuntar(const char *archivo, int linea, int columna, int ancho, int error, const char *mensaje) {
    _ps = realloc(_ps, sizeof(Problema) * (size_t)(_nps + 1));
    Problema p = { strdup(archivo), strdup(mensaje), linea, columna, ancho, error };
    _ps[_nps++] = p;
}
static void apuntar_aviso(int linea, const char *mensaje) { apuntar(_archivo, linea, -1, 0, 0, mensaje); }

/* ── Lo que importa, y lo que importa lo importado ── */
static char **_vistos;
static int _nvistos;

/* "a/./b/../c" → "a/c": el mismo archivo, siempre con la misma ruta. Si no, dos
   que se importan el uno al otro darían rutas cada vez más largas. */
static void simplificar(char *ruta) {
    char *partes[256], copia[1024], *guarda = copia;
    int n = 0, raiz = ruta[0] == '/';
    snprintf(copia, sizeof copia, "%s", ruta);
    while (guarda) {
        char *p = guarda, *b = strchr(p, '/');
        guarda = b ? b + 1 : NULL;
        if (b) *b = '\0';
        if (!p[0] || !strcmp(p, ".")) continue;
        if (!strcmp(p, "..") && n > 0 && strcmp(partes[n-1], "..") != 0) { n--; continue; }
        if (n == 256) return;
        partes[n++] = p;
    }
    char *o = ruta;
    if (raiz) *o++ = '/';
    for (int i = 0; i < n; i++) o += sprintf(o, "%s%s", i ? "/" : "", partes[i]);
    *o = '\0';
}

static void mirar_imports(Nodo *programa, const char *archivo, const char *desde, int grave);

static void mirar_import(Nodo *n, const char *archivo, const char *desde, int grave) {
    const char *nom = n->importar.nombre;
    char msg[1200], ruta[1024];
    if (revisor_import_roto(nom, desde, msg, sizeof msg)) {
        apuntar(archivo, n->linea, -1, 0, grave, msg);
        return;
    }
    int paquete = !strncmp(nom, "paquete:", 8);
    if (paquete) { if (!paquetes_resolver(nom + 8, ruta, sizeof ruta)) return; }
    else if (!strncmp(nom, "./", 2) || !strncmp(nom, "../", 3)) {
        if (!interprete_resolver_import(desde, nom, ruta, sizeof ruta)) return;
    } else return;                                       /* un módulo de Lince */
    simplificar(ruta);
    for (int i = 0; i < _nvistos; i++) if (!strcmp(_vistos[i], ruta)) return;
    _vistos = realloc(_vistos, sizeof(char *) * (size_t)(_nvistos + 1));
    _vistos[_nvistos++] = strdup(ruta);
    char *texto = interprete_leer_fuente(ruta);
    if (!texto) return;
    int linea, columna, ancho;
    if (lsp_comprobar_sintaxis(texto, &linea, &columna, &ancho, msg, sizeof msg))
        apuntar(ruta, linea, columna, ancho, grave, msg);
    else {
        Nodo *ast = lsp_avisos(texto, NULL);
        mirar_imports(ast, ruta, paquete ? desde : ruta, grave);   /* un paquete no cambia desde dónde se busca */
    }
    free(texto);
}

typedef struct { Nodo **v; int n; } Lista;
static void juntar(Nodo *n, void *ctx) {
    Lista *l = ctx;
    if (n->tipo != NODO_IMPORTAR) return;
    l->v = realloc(l->v, sizeof(Nodo *) * (size_t)(l->n + 1));
    l->v[l->n++] = n;
}

static void mirar_imports(Nodo *programa, const char *archivo, const char *desde, int grave) {
    Lista l = { NULL, 0 };
    revisor_recorrer(programa, juntar, &l);
    for (int i = 0; i < l.n; i++) {
        /* dentro de una función o de un 'si', el programa arranca igual */
        int fuera = 0;
        for (int k = 0; k < programa->bloque.cantidad && !fuera; k++) fuera = programa->bloque.sentencias[k] == l.v[i];
        mirar_import(l.v[i], archivo, desde, grave && fuera);
    }
    free(l.v);
}

/* ── Los guiones del módulo historia ──
   Los lee el propio módulo (src/lince/historia.lince): aquí solo se le pregunta. */
static int termina_en(const char *s, const char *fin) {
    size_t a = strlen(s), b = strlen(fin);
    return a > b && !strcmp(s + a - b, fin);
}

static void mirar_historia(const char *ruta) {
    size_t n = strlen(ruta);
    char *codigo = malloc(n * 2 + 200), *o = codigo;
    o += sprintf(o, "importar \"historia\"\nsea lo_que_hay = historia.revisar_texto(\"");
    for (const char *p = ruta; *p; p++) { if (strchr("\"\\{", *p)) *o++ = '\\'; *o++ = *p; }
    strcpy(o, "\")\n");
    Interprete *interp = interprete_crear();
    int cnt = 0;
    Lexer *lx = lexer_crear(codigo);
    Token *tok = lexer_tokenizar(lx, &cnt);
    Nodo *programa = parser_parsear(parser_crear(tok, cnt));
    char msg[1200] = "";
    if (interprete_ejecutar_recargable(interp, programa, msg, sizeof msg) != 0) { apuntar(ruta, 1, -1, 0, 1, msg); free(codigo); return; }
    Valor *v = NULL;
    for (int i = 0; i < interp->global->cantidad; i++)
        if (!strcmp(interp->global->vars[i].nombre, "lo_que_hay")) v = interp->global->vars[i].valor;
    char *t = v && v->tipo == VAL_TEXTO ? strdup(v->texto) : strdup("");
    for (char *l = t; *l; ) {
        char *fin = strchr(l, '\n'), *a = strchr(l, '\t'), *b = a ? strchr(a + 1, '\t') : NULL;
        if (!fin || !b || b > fin) break;
        *fin = *b = '\0';
        apuntar(ruta, atoi(a + 1), -1, 0, l[0] == 'e', b + 1);
        l = fin + 1;
    }
    free(t);
    free(codigo);
}

/* historia.cargar("x.historia") en el programa: también se mira */
static void mirar_historias(const char *codigo) {
    int cnt = 0;
    Lexer *lx = lexer_crear(codigo);
    Token *tok = lexer_tokenizar(lx, &cnt);
    for (int i = 2; i < cnt; i++) {
        if (tok[i].tipo != TOK_TEXTO || !tok[i].valor || !termina_en(tok[i].valor, ".historia")) continue;
        if (tok[i - 1].tipo != TOK_PAREN_IZQ || !tok[i - 2].valor || strcmp(tok[i - 2].valor, "cargar") != 0) continue;
        char ruta[1100];
        const char *b = strrchr(_archivo, '/');
        snprintf(ruta, sizeof ruta, "%.*s%s", tok[i].valor[0] == '/' || !b ? 0 : (int)(b - _archivo + 1), _archivo, tok[i].valor);
        FILE *f = fopen(ruta, "rb");
        if (!f) { snprintf(ruta, sizeof ruta, "%s", tok[i].valor); f = fopen(ruta, "rb"); }
        if (f) { fclose(f); mirar_historia(ruta); }
        else {
            char msg[1300];
            snprintf(msg, sizeof msg, "No encuentro la historia '%s'.", tok[i].valor);
            apuntar(_archivo, tok[i].linea, -1, 0, 1, msg);
        }
    }
}

/* ── Contarlo ── */
static void json_texto(const char *s) {
    putchar('"');
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { putchar('\\'); putchar(c); }
        else if (c < 0x20) printf("\\u%04x", c);
        else putchar(c);
    }
    putchar('"');
}

static int contar(int json, int estricto) {
    int errores = 0, avisos = 0;
    for (int i = 0; i < _nps; i++) { if (_ps[i].error) errores++; else avisos++; }
    int mal = errores > 0 || (estricto && avisos > 0);
    if (json) {
        printf("{\"archivo\": ");
        json_texto(_archivo);
        printf(", \"ok\": %s, \"errores\": %d, \"avisos\": %d, \"problemas\": [", mal ? "false" : "true", errores, avisos);
        for (int i = 0; i < _nps; i++) {
            Problema *p = &_ps[i];
            printf("%s\n  {\"tipo\": \"%s\", \"archivo\": ", i ? "," : "", p->error ? "error" : "aviso");
            json_texto(p->archivo);
            printf(", \"linea\": %d", p->linea);
            if (p->columna >= 0) printf(", \"columna\": %d, \"ancho\": %d", p->columna + 1, p->ancho);
            printf(", \"mensaje\": ");
            json_texto(p->mensaje);
            printf("}");
        }
        printf("%s]}\n", _nps ? "\n" : "");
        return mal;
    }
    for (int e = 0; e < 2; e++)                          /* primero los avisos; los errores, al final */
        for (int i = 0; i < _nps; i++) {
            Problema *p = &_ps[i];
            if (p->error != e) continue;
            int otro = strcmp(p->archivo, _archivo) != 0;
            fprintf(stderr, e ? "\n❌ Error en línea %d%s%s:\n   %s\n" : "⚠️  Aviso en línea %d%s%s: %s\n",
                    p->linea, otro ? " de " : "", otro ? p->archivo : "", p->mensaje);
        }
    fflush(stderr);
    if (errores) fprintf(stderr, "\n❌ %s no puede arrancar.\n\n", _archivo);
    else if (mal) fprintf(stderr, "❌ %s: %d aviso%s, y con --estricto no puede haber ninguno.\n", _archivo, avisos, avisos == 1 ? "" : "s");
    else printf("✅ Sintaxis correcta: %s\n", _archivo);
    return mal;
}

int comprobar_ejecutar(int argc, char *argv[]) {
    int json = 0, estricto = 0, solo_sintaxis = 0;
    const char *ruta = NULL;
    _archivo = NULL;
    for (int i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--json")) json = 1;
        else if (!strcmp(argv[i], "--estricto")) estricto = 1;
        else if (!strcmp(argv[i], "--solo-sintaxis")) solo_sintaxis = 1;
        else if (!strncmp(argv[i], "--", 2)) {
            fprintf(stderr, "\n❌ Opción desconocida: %s\n   Uso: lince comprobar [--estricto] [--json] <archivo.lince>\n\n", argv[i]);
            return 1;
        }
        else if (!_archivo) _archivo = argv[i];
        else ruta = argv[i];
    }
    if (!_archivo) {
        fprintf(stderr, "\n❌ Uso: lince comprobar [--estricto] [--json] <archivo.lince o .historia>\n"
                        "   --estricto: los avisos también cuentan como fallo (sale con 1)\n"
                        "   --json: el resultado, para otro programa\n\n");
        return 1;
    }
    char *codigo = interprete_leer_fuente(_archivo);
    if (!codigo) {
        if (json) { apuntar(_archivo, 1, -1, 0, 1, "No se encontró el archivo."); return contar(1, estricto); }
        fprintf(stderr, "\n❌ Error:\n   No se encontró el archivo '%s'.\n   Comprueba que la ruta sea correcta.\n\n", _archivo);
        return 1;
    }
    if (termina_en(_archivo, ".historia")) {
        mirar_historia(_archivo);
        return contar(json, estricto);
    }
    if (solo_sintaxis) { lsp_avisos(codigo, NULL); return 0; }

    /* El editor comprueba una copia y pasa la ruta de verdad: solo ese texto */
    lsp_fijar_ruta(ruta ? ruta : _archivo);
    if (ruta) {
        lsp_analizar(codigo);            /* termina el proceso si hay un error */
        printf("✅ Sintaxis correcta: %s\n", _archivo);
        return 0;
    }

    if (json) {
        char msg[1200];
        int linea, columna, ancho;
        if (lsp_comprobar_sintaxis(codigo, &linea, &columna, &ancho, msg, sizeof msg)) {
            apuntar(_archivo, linea, columna, ancho, 1, msg);
            return contar(1, estricto);
        }
    }
    interprete_fijar_principal(_archivo);                /* los paquetes, junto a él */
    revisor_callar_imports(1);
    Nodo *programa = lsp_avisos(codigo, apuntar_aviso);  /* sin --json, un error de sintaxis se dice aquí y termina */
    mirar_imports(programa, _archivo, _archivo, 1);
    mirar_historias(codigo);
    return contar(json, estricto);
}
