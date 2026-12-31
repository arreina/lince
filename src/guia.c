/*
 * 🐆 Lince — guia.c
 * 'lince guia' (ver guia.h). Busca en el Markdown de la especificación: en los
 * títulos y en las tablas de funciones.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "guia.h"

#ifdef __ANDROID__       /* en el móvil no hay a quién enseñársela */
int guia_mostrar(const char *tema) { (void)tema; return 1; }
#else
#include "texto_guia.h"
#include "texto_especificacion.h"

typedef struct { const char *s; int n, titulo; } Linea;    /* titulo: 1 a 6, o 0 */
static Linea *_ls;
static int _nls;

/* Los '#' de un bloque de código son comentarios, no títulos */
static void partir(const char *t) {
    int codigo = 0, cap = 0;
    while (*t) {
        int n = (int)strcspn(t, "\n");
        if (_nls == cap) _ls = realloc(_ls, sizeof(Linea) * (size_t)(cap = cap ? cap * 2 : 4096));
        const char *c = t;
        while (*c == ' ') c++;
        if (!strncmp(c, "```", 3)) codigo = !codigo;
        int k = 0;
        if (!codigo) while (k < 6 && t[k] == '#') k++;
        if (k && t[k] != ' ') k = 0;
        _ls[_nls].s = t; _ls[_nls].n = n; _ls[_nls++].titulo = k;
        t += n;
        if (*t) t++;
    }
}

/* Sin mayúsculas ni tildes, para buscar "fisica" y "Física" */
static void plegar(const char *s, int n, char *out, size_t max) {
    static const char *const T[][2] = { {"á","a"},{"é","e"},{"í","i"},{"ó","o"},{"ú","u"},{"ü","u"},{"ñ","n"},
                                        {"Á","a"},{"É","e"},{"Í","i"},{"Ó","o"},{"Ú","u"},{"Ñ","n"} };
    size_t k = 0;
    for (int i = 0; i < n && k + 1 < max; ) {
        int j = 0;
        while (j < 13 && (i + 1 >= n || strncmp(s + i, T[j][0], 2) != 0)) j++;
        if (j < 13) { out[k++] = T[j][1][0]; i += 2; }
        else { char c = s[i++]; out[k++] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c); }
    }
    out[k] = '\0';
}

static int fin_de(int i) {
    int f = i + 1;
    while (f < _nls && !(_ls[f].titulo && _ls[f].titulo <= _ls[i].titulo)) f++;
    return f;
}
static void escribir(int a, int b) {
    while (b > a && (_ls[b-1].n == 0 || !strncmp(_ls[b-1].s, "---", 3))) b--;
    for (; a < b; a++) printf("%.*s\n", _ls[a].n, _ls[a].s);
}

static int de_id(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

/* ¿Nombra a la función 'f' como tal: 'f(' o '`f`', sin nada pegado delante? */
static int nombra(const char *t, const char *f) {
    size_t l = strlen(f);
    for (const char *p = t; (p = strstr(p, f)); p++)
        if ((p == t || (!de_id(p[-1]) && p[-1] != '.')) && p[l] == '(') return 1;
    return 0;
}

/* La primera celda de una fila de tabla ("| `f(x)` | hace... |"), o 0 */
static int celda(const Linea *l, char *out, size_t max) {
    if (l->n < 3 || l->s[0] != '|' || l->s[1] != ' ') return 0;
    const char *f = strstr(l->s + 2, " | ");
    if (!f || f > l->s + l->n) return 0;
    snprintf(out, max, "%.*s", (int)(f - l->s - 2), l->s + 2);
    return out[0] == '`';
}

/* La sección "### `modulo`", o -1 */
static int modulo(const char *nombre, size_t n) {
    for (int i = 0; i < _nls; i++)
        if (_ls[i].titulo == 3 && !strncmp(_ls[i].s, "### `", 5) && !strncmp(_ls[i].s + 5, nombre, n) && _ls[i].s[5 + n] == '`') return i;
    return -1;
}

/* 'juego.colision', 'juego.mapa.mover' o solo 'colision'. Cuántas ha encontrado. */
static int funcion(const char *tema) {
    int a = 0, b = _nls, hay = 0;
    const char *f = tema, *punto = strchr(tema, '.');
    if (punto) {
        int m = modulo(tema, (size_t)(punto - tema));
        if (m >= 0) { a = m; b = fin_de(m); f = punto + 1; }
    }
    char c[2048], completa[300];
    int vieja = 0;                   /* la tabla de lo que cambió de la 1.x: lo de antes ya no vale */
    for (int i = a; i < b; i++) {
        if (_ls[i].titulo == 2) vieja = !strncmp(_ls[i].s, "## De la 1.x", 12);
        if (!vieja && celda(&_ls[i], c, sizeof c) && nombra(c, f)) { printf("%.*s\n", _ls[i].n, _ls[i].s); hay++; }
    }
    if (hay) return hay;
    /* los módulos sin tabla enseñan sus funciones en un ejemplo: 'sistema.pid()   # ...' */
    snprintf(completa, sizeof completa, "%s", tema);
    for (int i = a; i < b; i++) {
        char l[1024];
        snprintf(l, sizeof l, "%.*s", _ls[i].n, _ls[i].s);
        if (nombra(l, completa)) { printf("%s\n", l); hay++; }
        if (hay >= 12) break;
    }
    return hay;
}

int guia_mostrar(const char *tema) {
    if (!tema) { fputs(TEXTO_GUIA, stdout); return 0; }
    partir(TEXTO_ESPECIFICACION);
    if (!strcmp(tema, "temas")) {
        for (int i = 0; i < _nls; i++)
            if (_ls[i].titulo == 2 || _ls[i].titulo == 3)
                printf("%s%.*s\n", _ls[i].titulo == 3 ? "    " : "", _ls[i].n - _ls[i].titulo - 1, _ls[i].s + _ls[i].titulo + 1);
        return 0;
    }
    /* un módulo: si es largo, la lista de lo que tiene */
    int m = modulo(tema, strlen(tema));
    if (m >= 0) {
        int f = fin_de(m);
        if (f - m < 150) { escribir(m, f); return 0; }
        printf("Lo que hay en '%s' ('lince guia %s.nombre' para verlo):\n\n", tema, tema);
        char c[2048];
        for (int i = m; i < f; i++) {
            if (_ls[i].n > 4 && !strncmp(_ls[i].s, "**", 2)) {
                const char *cierre = strstr(_ls[i].s + 2, "**");
                if (cierre && cierre < _ls[i].s + _ls[i].n) printf("\n%.*s\n", (int)(cierre - _ls[i].s - 2), _ls[i].s + 2);
            } else if (celda(&_ls[i], c, sizeof c)) printf("  %s\n", c);
        }
        return 0;
    }
    if (funcion(tema)) return 0;
    /* un título que lo diga; el que es igual, antes que el que solo lo contiene */
    char q[300], t[600];
    plegar(tema, (int)strlen(tema), q, sizeof q);
    for (int exacto = 1; exacto >= 0; exacto--)
        for (int i = 0; i < _nls; i++) {
            if (_ls[i].titulo < 2) continue;
            plegar(_ls[i].s + _ls[i].titulo + 1, _ls[i].n - _ls[i].titulo - 1, t, sizeof t);
            if (exacto ? strcmp(t, q) != 0 : strstr(t, q) == NULL) continue;
            escribir(i, fin_de(i));
            return 0;
        }
    /* un apartado en negrita ("**Física sencilla.** ..."), hasta el siguiente */
    for (int i = 1; i < _nls; i++) {
        const char *cierre = !strncmp(_ls[i].s, "**", 2) && !_ls[i-1].n ? strstr(_ls[i].s + 2, "**") : NULL;
        if (!cierre || cierre > _ls[i].s + _ls[i].n) continue;
        plegar(_ls[i].s + 2, (int)(cierre - _ls[i].s - 2), t, sizeof t);
        if (!q[0] || !strstr(t, q)) continue;
        int f = i + 1;
        while (f < _nls && !_ls[f].titulo && (strncmp(_ls[f].s, "**", 2) != 0 || _ls[f-1].n)) f++;
        escribir(i, f);
        return 0;
    }
    /* y si no, las líneas que lo nombran */
    int hay = 0;
    for (int i = 0; i < _nls && hay < 8; i++) {
        char l[2048];
        snprintf(l, sizeof l, "%.*s", _ls[i].n, _ls[i].s);
        plegar(l, (int)strlen(l), t, sizeof t);
        if (q[0] && strstr(t, q)) { printf("%s\n", l); hay++; }
    }
    if (hay) return 0;
    fprintf(stderr, "❌ No hay nada sobre '%s'. Los temas: lince guia temas\n", tema);
    return 1;
}
#endif
