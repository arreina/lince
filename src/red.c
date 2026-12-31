/*
 * 🐆 Lince — red.c
 * Partidas en red (ver red.h).
 *
 * Quien crea la partida es el jugador 1 y reparte los mensajes. Cada trama lleva
 * delante su largo (4 bytes) y su tipo (1 byte):
 *   del que se une:      H versión\njuego\nnombre   ·   M destino(1) JSON   ·   P (sigo aquí)
 *   del que la creó:     B id(1)                    ·   N motivo            ·   M de(1) JSON   ·   P
 *                        E id(1) nombre             ·   S id(1)
 * Lo que llega de fuera no es de fiar: los largos tienen tope, el número de quien
 * envía lo pone el que creó la partida (nadie puede hacerse pasar por otro), y
 * quien manda algo mal hecho, se calla demasiado o no lee lo que recibe, se va fuera.
 */
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET Conexion;
typedef int Largo;
#define NINGUNA INVALID_SOCKET
#define cerrar_conexion closesocket
#define ERROR_RED() WSAGetLastError()
#define ES_ESPERAR(e) ((e) == WSAEWOULDBLOCK || (e) == WSAEINPROGRESS)
#define SIN_SENAL 0
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
typedef int Conexion;
typedef socklen_t Largo;
#define NINGUNA (-1)
#define cerrar_conexion close
#define ERROR_RED() errno
#define ES_ESPERAR(e) ((e) == EAGAIN || (e) == EWOULDBLOCK || (e) == EINPROGRESS || (e) == EINTR)
#ifdef MSG_NOSIGNAL
#define SIN_SENAL MSG_NOSIGNAL
#else
#define SIN_SENAL 0
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "modulos.h"
#include "red.h"

#define VERSION_RED    "LINCE-RED-1"
#define MAX_JUGADORES  16
#define MAX_ESPERANDO  8                    /* conexiones que aún no han saludado */
#define MAX_TRAMA      (64 * 1024 + 2)      /* 64 KB por mensaje */
#define MAX_SALIDA     (1024 * 1024)        /* lo que puede esperar quien no lee */
#define MAX_COLA       (4 * 1024 * 1024)    /* lo recibido que el juego no ha recogido */
#define SEG_SALUDO     8.0
#define SEG_CALLADO    20.0
#define SEG_PULSO      2.0
#define LARGO_NOMBRE   32

typedef struct { unsigned char *p; size_t n, cap; } Bolsa;
typedef struct {
    Conexion c;
    int id;                                 /* 0: aún no ha saludado */
    char nombre[LARGO_NOMBRE * 4 + 1];
    Bolsa entra, sale;
    double visto, pulso, desde;
    int fuera;                              /* se cierra en cuanto salga lo que tiene pendiente */
} Par;
typedef struct Suceso { struct Suceso *sig; char tipo; int de; char nombre[LARGO_NOMBRE * 4 + 1]; char *json; size_t largo; } Suceso;

enum { NADA, ANFITRION, CONECTANDO, SALUDANDO, DENTRO };
static struct {
    int modo;
    Conexion oye, avisos;                   /* la que espera a los demás; la que contesta a buscar() */
    Par pares[MAX_JUGADORES + MAX_ESPERANDO];     /* el que creó la partida: los demás; el que se une: pares[0] */
    int maximo, yo, puerto;
    char nombre[LARGO_NOMBRE * 4 + 1], juego[65], sala[LARGO_NOMBRE * 4 + 1], motivo[200];
    struct { int id; char nombre[LARGO_NOMBRE * 4 + 1]; } gente[MAX_JUGADORES];
    int ngente;
    Suceso *primero, *ultimo;
    size_t cola;
    unsigned clave;                         /* distinta en cada partida: para no repetirla en buscar() */
} R = { .oye = NINGUNA, .avisos = NINGUNA };

#define MAX_SALAS 32
static struct {
    Conexion c;
    int puerto;
    char juego[65];
    double preguntado;
    struct { unsigned clave; char ip[48], sala[LARGO_NOMBRE * 4 + 1]; int jugadores, maximo; double visto; } s[MAX_SALAS];
    int n;
} B = { .c = NINGUNA };

/* ── Ayudas ── */
static Valor *fallo(const char *tipo, const char *msg) {
    hay_error = 1;
    if (valor_error) valor_destruir(valor_error);
    valor_error = valor_error_nuevo(tipo, msg, 0);
    return valor_nulo();
}

static double reloj(void) {
#ifdef _WIN32
    return GetTickCount64() / 1000.0;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
#endif
}

static int arrancar(void) {
#ifdef _WIN32
    static int hecho;
    WSADATA d;
    if (!hecho && WSAStartup(MAKEWORD(2, 2), &d) != 0) return 0;
    hecho = 1;
#endif
    return 1;
}

/* Que no bloquee, y que no la hereden los programas que lance el juego */
static int preparar(Conexion c) {
#ifdef _WIN32
    u_long si = 1;
    SetHandleInformation((HANDLE)c, HANDLE_FLAG_INHERIT, 0);
    return ioctlsocket(c, FIONBIO, &si) == 0;
#else
    if (c >= FD_SETSIZE) return 0;                    /* no cabría en select() */
    fcntl(c, F_SETFD, FD_CLOEXEC);
    return fcntl(c, F_SETFL, fcntl(c, F_GETFL, 0) | O_NONBLOCK) == 0;
#endif
}
static void sin_retraso(Conexion c) {
    int si = 1;
    setsockopt(c, IPPROTO_TCP, TCP_NODELAY, (const char *)&si, sizeof si);
}
static void cerrar(Conexion *c) { if (*c != NINGUNA) cerrar_conexion(*c); *c = NINGUNA; }

static int meter(Bolsa *b, const void *p, size_t n) {
    if (b->n + n > b->cap) {
        size_t cap = (b->n + n) * 2;
        unsigned char *q = realloc(b->p, cap);
        if (!q) return 0;
        b->p = q; b->cap = cap;
    }
    if (n) memcpy(b->p + b->n, p, n);
    b->n += n;
    return 1;
}
static void sacar(Bolsa *b, size_t n) { memmove(b->p, b->p + n, b->n - n); b->n -= n; }
static void vaciar(Bolsa *b) { free(b->p); memset(b, 0, sizeof *b); }

/* Un nombre de fuera: sin caracteres de control, UTF-8 bien hecho y con tope de letras */
static void limpiar_nombre(const char *de, size_t n, char *a) {
    size_t k = 0;
    int letras = 0;
    for (size_t i = 0; i < n && letras < LARGO_NOMBRE; ) {
        unsigned char c = (unsigned char)de[i];
        size_t l = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
        int bien = l > 0 && i + l <= n && c >= 0x20 && c != 0x7F && !(c == 0xC2 && l == 2 && i + 1 < n && (unsigned char)de[i + 1] < 0xA0);
        for (size_t j = 1; bien && j < l; j++) if (((unsigned char)de[i + j] & 0xC0) != 0x80) bien = 0;
        if (!bien) { i++; continue; }
        memcpy(a + k, de + i, l);
        k += l; i += l; letras++;
    }
    a[k] = '\0';
}

static void suceso(char tipo, int de, const char *nombre, const unsigned char *json, size_t largo) {
    Suceso *s = calloc(1, sizeof *s);
    if (!s) return;
    s->tipo = tipo; s->de = de;
    if (nombre) snprintf(s->nombre, sizeof s->nombre, "%s", nombre);
    if (json) {
        s->json = malloc(largo + 1);
        if (!s->json) { free(s); return; }
        memcpy(s->json, json, largo);
        s->json[largo] = '\0';
        s->largo = largo;
    }
    R.cola += sizeof *s + largo;
    if (R.ultimo) R.ultimo->sig = s; else R.primero = s;
    R.ultimo = s;
}
static Suceso *siguiente(void) {
    Suceso *s = R.primero;
    if (!s) return NULL;
    R.primero = s->sig;
    if (!R.primero) R.ultimo = NULL;
    R.cola -= sizeof *s + s->largo;
    return s;
}
static void soltar(Suceso *s) { free(s->json); free(s); }

static void gente_entra(int id, const char *nombre) {
    if (R.ngente == MAX_JUGADORES) return;
    int k = R.ngente++;                                            /* por orden de número */
    while (k > 0 && R.gente[k - 1].id > id) { R.gente[k] = R.gente[k - 1]; k--; }
    R.gente[k].id = id;
    snprintf(R.gente[k].nombre, sizeof R.gente[k].nombre, "%s", nombre);
}
static int gente_sale(int id, char *nombre) {
    for (int i = 0; i < R.ngente; i++)
        if (R.gente[i].id == id) {
            if (nombre) snprintf(nombre, sizeof R.gente[i].nombre, "%s", R.gente[i].nombre);
            memmove(&R.gente[i], &R.gente[i + 1], sizeof R.gente[0] * (size_t)(R.ngente - i - 1));
            R.ngente--;
            return 1;
        }
    return 0;
}

/* ── Enviar y recibir tramas ── */
static void par_soltar(Par *p) {
    cerrar(&p->c);
    vaciar(&p->entra); vaciar(&p->sale);
    memset(p, 0, sizeof *p);
    p->c = NINGUNA;
}

static void trama(Par *p, char tipo, const unsigned char *a, size_t na, const void *b, size_t nb) {
    if (p->c == NINGUNA || p->fuera) return;
    size_t n = 1 + na + nb;
    if (p->sale.n + n + 4 > MAX_SALIDA) { p->fuera = 2; return; }  /* no lee: fuera */
    unsigned char cab[5] = {(unsigned char)(n >> 24), (unsigned char)(n >> 16), (unsigned char)(n >> 8), (unsigned char)n, (unsigned char)tipo};
    if (!meter(&p->sale, cab, 5) || !meter(&p->sale, a, na) || !meter(&p->sale, b, nb)) p->fuera = 2;
    p->pulso = reloj();
}

/* 0 si la conexión ya no vale */
static int empujar(Par *p) {
    while (p->sale.n > 0) {
        int k = (int)send(p->c, (const char *)p->sale.p, p->sale.n > 65536 ? 65536 : (int)p->sale.n, SIN_SENAL);
        if (k <= 0) return k < 0 && ES_ESPERAR(ERROR_RED());
        sacar(&p->sale, (size_t)k);
    }
    return 1;
}
static int leer(Par *p) {
    unsigned char t[16384];
    for (int vez = 0; vez < 16 && R.cola < MAX_COLA; vez++) {      /* no más de 256 KB cada vez */
        int k = (int)recv(p->c, (char *)t, sizeof t, 0);
        if (k == 0) return 0;
        if (k < 0) return ES_ESPERAR(ERROR_RED());
        p->visto = reloj();
        if (!meter(&p->entra, t, (size_t)k)) return 0;
        if (k < (int)sizeof t) break;
    }
    return 1;
}
/* La primera trama completa: 1 si la hay, 0 si falta, -1 si está mal */
static int hay_trama(Par *p, unsigned char **t, size_t *n) {
    if (p->entra.n < 4) return 0;
    const unsigned char *q = p->entra.p;
    size_t l = (size_t)q[0] << 24 | (size_t)q[1] << 16 | (size_t)q[2] << 8 | q[3];
    if (l < 1 || l > MAX_TRAMA || (!p->id && R.modo == ANFITRION && l > 512)) return -1;
    if (p->entra.n < 4 + l) return 0;
    *t = p->entra.p + 4; *n = l;
    return 1;
}

static void red_parar(const char *motivo) {
    for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++)
        if (R.pares[i].c != NINGUNA) { empujar(&R.pares[i]); par_soltar(&R.pares[i]); }
    cerrar(&R.oye); cerrar(&R.avisos);
    R.modo = NADA; R.ngente = 0; R.yo = 0;
    snprintf(R.motivo, sizeof R.motivo, "%s", motivo ? motivo : "");
}

/* ── El que creó la partida ── */
static void a_todos(int menos, char tipo, const unsigned char *a, size_t na, const void *b, size_t nb) {
    for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++)
        if (R.pares[i].id && R.pares[i].id != menos) trama(&R.pares[i], tipo, a, na, b, nb);
}

static void echar(Par *p) {
    int id = p->id;
    char nombre[LARGO_NOMBRE * 4 + 1] = "";
    empujar(p);
    par_soltar(p);
    if (!id || !gente_sale(id, nombre)) return;
    unsigned char b[1] = {(unsigned char)id};
    a_todos(id, 'S', b, 1, NULL, 0);
    suceso('S', id, nombre, NULL, 0);
}

static void rechazar(Par *p, const char *motivo) { trama(p, 'N', NULL, 0, motivo, strlen(motivo)); p->fuera = 1; p->desde = reloj(); }

static void saluda(Par *p, const unsigned char *t, size_t n) {
    char s[513];
    if (n > 512) n = 512;
    memcpy(s, t, n);
    s[n] = '\0';
    char *juego = strchr(s, '\n'), *nombre = juego ? strchr(juego + 1, '\n') : NULL;
    if (!nombre) { p->fuera = 2; return; }
    *juego++ = '\0'; *nombre++ = '\0';
    if (strcmp(s, VERSION_RED) != 0) { rechazar(p, "usa otra versión de Lince, que no se entiende con esta"); return; }
    if (strcmp(juego, R.juego) != 0) { rechazar(p, "es otro juego, u otra versión de este"); return; }
    if (R.ngente >= R.maximo) { rechazar(p, "la partida está llena"); return; }
    int id = 2;
    for (int i = 0; i < R.ngente; i++) if (R.gente[i].id == id) id++;
    char limpio[LARGO_NOMBRE * 4 + 1];
    limpiar_nombre(nombre, strlen(nombre), limpio);
    if (!limpio[0]) snprintf(limpio, sizeof limpio, "Jugador %d", id);
    p->id = id;
    snprintf(p->nombre, sizeof p->nombre, "%s", limpio);
    unsigned char b[1] = {(unsigned char)id};
    trama(p, 'B', b, 1, NULL, 0);
    for (int i = 0; i < R.ngente; i++) {                            /* quién estaba ya */
        unsigned char g[1] = {(unsigned char)R.gente[i].id};
        trama(p, 'E', g, 1, R.gente[i].nombre, strlen(R.gente[i].nombre));
    }
    gente_entra(id, limpio);
    a_todos(id, 'E', b, 1, limpio, strlen(limpio));
    suceso('E', id, limpio, NULL, 0);
}

static void reparte(Par *p, const unsigned char *t, size_t n) {
    if (n < 2 || memchr(t + 1, 0, n - 1)) { p->fuera = 2; return; }
    int destino = t[0];
    unsigned char de[1] = {(unsigned char)p->id};
    if (destino == 0) a_todos(p->id, 'M', de, 1, t + 1, n - 1);
    else if (destino != 1) for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++)
        if (R.pares[i].id == destino) trama(&R.pares[i], 'M', de, 1, t + 1, n - 1);
    if (destino <= 1) suceso('M', p->id, NULL, t + 1, n - 1);
}

static void contestar_buscar(void) {
    char t[256];
    for (int vez = 0; vez < 20; vez++) {
        struct sockaddr_in de;
        Largo ld = sizeof de;
        int k = (int)recvfrom(R.avisos, t, sizeof t - 1, 0, (struct sockaddr *)&de, &ld);
        if (k <= 0) return;
        t[k] = '\0';
        char espera[120], r[400];
        snprintf(espera, sizeof espera, "%s?\n%s", VERSION_RED, R.juego);
        if (strcmp(t, espera) != 0) continue;
        int l = snprintf(r, sizeof r, "%s!\n%s\n%d\n%d\n%u\n%s", VERSION_RED, R.juego, R.ngente, R.maximo, R.clave, R.sala);
        sendto(R.avisos, r, l, 0, (struct sockaddr *)&de, ld);
    }
}

static void atender_anfitrion(double t) {
    for (;;) {
        Conexion c = accept(R.oye, NULL, NULL);
        if (c == NINGUNA) break;
        Par *libre = NULL;
        int esperando = 0;
        for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++) {
            if (R.pares[i].c == NINGUNA) { if (!libre) libre = &R.pares[i]; }
            else if (!R.pares[i].id) esperando++;
        }
        if (!libre || esperando >= MAX_ESPERANDO || !preparar(c)) { cerrar_conexion(c); continue; }
        sin_retraso(c);
        libre->c = c;
        libre->desde = libre->visto = libre->pulso = t;
    }
    if (R.avisos != NINGUNA) contestar_buscar();
    for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++) {
        Par *p = &R.pares[i];
        if (p->c == NINGUNA) continue;
        int vivo = p->fuera ? 1 : leer(p), r = 0;
        unsigned char *tr;
        size_t n;
        while (!p->fuera && (r = hay_trama(p, &tr, &n)) > 0) {
            char tipo = (char)tr[0];
            if (!p->id) { if (tipo == 'H') saluda(p, tr + 1, n - 1); else p->fuera = 2; }
            else if (tipo == 'M') reparte(p, tr + 1, n - 1);
            else if (tipo != 'P') p->fuera = 2;
            sacar(&p->entra, 4 + n);
        }
        if (r < 0 || p->fuera == 2 || (!p->id && !p->fuera && t - p->desde > SEG_SALUDO) || (p->id && t - p->visto > SEG_CALLADO)) vivo = 0;
        if (vivo && p->id && t - p->pulso > SEG_PULSO) trama(p, 'P', NULL, 0, NULL, 0);
        if (vivo) vivo = empujar(p);
        if (p->fuera == 1 && (p->sale.n == 0 || t - p->desde > 2)) vivo = 0;      /* ya se le ha dicho por qué */
        if (!vivo) echar(p);
    }
}

/* ── El que se une ── */
static void perdida(const char *motivo) {
    red_parar(motivo);
    suceso('F', 0, NULL, NULL, 0);                                  /* "fin": con red.motivo() */
}

static void atender_unido(double t) {
    Par *p = &R.pares[0];
    if (R.modo == CONECTANDO) {
        fd_set w, e;
        struct timeval cero = {0, 0};
        FD_ZERO(&w); FD_ZERO(&e);
        FD_SET(p->c, &w); FD_SET(p->c, &e);
        if (select((int)p->c + 1, NULL, &w, &e, &cero) > 0) {
            int err = 0;
            Largo l = sizeof err;
            getsockopt(p->c, SOL_SOCKET, SO_ERROR, (char *)&err, &l);
            if (err || !FD_ISSET(p->c, &w)) { perdida("no hay ninguna partida en esa dirección"); return; }
            sin_retraso(p->c);
            R.modo = SALUDANDO;
            p->visto = p->desde = t;
            char s[400];
            int n = snprintf(s, sizeof s, "%s\n%s\n%s", VERSION_RED, R.juego, R.nombre);
            trama(p, 'H', NULL, 0, s, (size_t)n);
        } else if (t - p->desde > SEG_SALUDO) { perdida("no contesta nadie en esa dirección"); return; }
        else return;
    }
    int vivo = leer(p), r = 0;
    unsigned char *tr;
    size_t n;
    while ((r = hay_trama(p, &tr, &n)) > 0) {
        char tipo = (char)tr[0];
        const unsigned char *d = tr + 1;
        size_t l = n - 1;
        char nombre[LARGO_NOMBRE * 4 + 1];
        if (tipo == 'N') {
            char m[161];
            snprintf(m, sizeof m, "%.*s", (int)(l > 160 ? 160 : l), (const char *)d);
            for (char *c = m; *c; c++) if ((unsigned char)*c < 0x20 || *c == 0x7F) *c = ' ';
            perdida(m);
            return;
        }
        if (tipo == 'B' && R.modo == SALUDANDO && l == 1 && d[0] >= 2 && d[0] <= MAX_JUGADORES) {
            R.modo = DENTRO;
            R.yo = d[0];
            gente_entra(R.yo, R.nombre[0] ? R.nombre : "");
            if (!R.nombre[0]) snprintf(R.gente[0].nombre, sizeof R.gente[0].nombre, "Jugador %d", R.yo);
            suceso('C', R.yo, NULL, NULL, 0);                       /* "conectado" */
        }
        else if (R.modo != DENTRO) { r = -1; break; }
        else if (tipo == 'E' && l >= 1 && d[0] >= 1 && d[0] <= MAX_JUGADORES) {
            limpiar_nombre((const char *)d + 1, l - 1, nombre);
            gente_sale(d[0], NULL);
            gente_entra(d[0], nombre);
            suceso('E', d[0], nombre, NULL, 0);
        }
        else if (tipo == 'S' && l == 1) { if (gente_sale(d[0], nombre)) suceso('S', d[0], nombre, NULL, 0); }
        else if (tipo == 'M' && l >= 2) suceso('M', d[0], NULL, d + 1, l - 1);
        else if (tipo != 'P') { r = -1; break; }
        sacar(&p->entra, 4 + n);
    }
    if (t - p->pulso > SEG_PULSO) trama(p, 'P', NULL, 0, NULL, 0);
    if (vivo) vivo = empujar(p);
    if (r < 0) perdida("la partida ha mandado algo que no se entiende");
    else if (p->fuera == 2) perdida("la conexión no da abasto con lo que se envía");
    else if (!vivo) perdida(R.modo == DENTRO ? "se ha cortado la conexión con la partida" : "la partida ha cerrado la conexión");
    else if (t - p->visto > SEG_CALLADO) perdida("la partida ha dejado de contestar");
}

static void atender(void) {
    if (R.modo == NADA) return;
    double t = reloj();
    if (R.modo == ANFITRION) atender_anfitrion(t); else atender_unido(t);
}

/* ── Las funciones del módulo ── */
static int opciones(Valor *op, const char *fn, const char *const *validas) {
    char msg[300];
    if (!op || op->tipo == VAL_NULO) return 1;
    if (op->tipo != VAL_DICCIONARIO) { snprintf(msg, sizeof msg, "%s(): las opciones van en un diccionario", fn); fallo("ErrorTipo", msg); return 0; }
    for (int i = 0; i < op->diccionario.cantidad; i++) {
        int k = 0;
        while (validas[k] && strcmp(validas[k], op->diccionario.claves[i])) k++;
        if (validas[k]) continue;
        int l = snprintf(msg, sizeof msg, "%s(): no conozco la opción '%.60s' (hay", fn, op->diccionario.claves[i]);
        for (k = 0; validas[k]; k++) l += snprintf(msg + l, sizeof msg - (size_t)l, " \"%s\"", validas[k]);
        snprintf(msg + l, sizeof msg - (size_t)l, ")");
        fallo("ErrorArgumento", msg);
        return 0;
    }
    return 1;
}
static Valor *opcion(Valor *op, const char *clave) {
    int k = op && op->tipo == VAL_DICCIONARIO ? valor_diccionario_buscar(op, clave) : -1;
    return k < 0 ? NULL : op->diccionario.valores[k];
}
/* Una opción de texto, limpia y con tope; 0 y el error si no es un texto */
static int opcion_texto(Valor *op, const char *clave, const char *fn, char *a) {
    a[0] = '\0';
    Valor *v = opcion(op, clave);
    if (!v || v->tipo == VAL_NULO) return 1;
    if (v->tipo != VAL_TEXTO) {
        char msg[120];
        snprintf(msg, sizeof msg, "%s(): \"%s\" es un texto", fn, clave);
        fallo("ErrorTipo", msg);
        return 0;
    }
    limpiar_nombre(v->texto, strlen(v->texto), a);
    return 1;
}
static int puerto_de(Valor **a, int n, int i, const char *fn) {
    if (i < n && a[i]->tipo == VAL_NUMERO && a[i]->numero >= 1024 && a[i]->numero <= 65535 && a[i]->numero == (int)a[i]->numero)
        return (int)a[i]->numero;
    char msg[160];
    snprintf(msg, sizeof msg, "%s(): el puerto es un número entero de 1024 a 65535 (el mismo para todos, por ejemplo 45454)", fn);
    fallo("ErrorArgumento", msg);
    return 0;
}
static void olvidar_sucesos(void) { Suceso *s; while ((s = siguiente())) soltar(s); }
static void empezar(void) {
    static int primera = 1;
    if (primera) for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++) R.pares[i].c = NINGUNA;
    primera = 0;
    red_parar(NULL);
    olvidar_sucesos();
}

static Conexion oir(int tipo, int puerto) {
    Conexion c = socket(AF_INET, tipo, 0);
    if (c == NINGUNA) return NINGUNA;
#ifndef _WIN32                                                       /* en Windows, dejaría a otro programa usar el mismo puerto */
    int si = 1;
    setsockopt(c, SOL_SOCKET, SO_REUSEADDR, &si, sizeof si);
#endif
    struct sockaddr_in d;
    memset(&d, 0, sizeof d);
    d.sin_family = AF_INET;
    d.sin_addr.s_addr = htonl(INADDR_ANY);
    d.sin_port = htons((unsigned short)puerto);
    if (!preparar(c) || bind(c, (struct sockaddr *)&d, sizeof d) != 0 || (tipo == SOCK_STREAM && listen(c, 8) != 0)) cerrar(&c);
    return c;
}

/* crear(puerto[, {"maximo", "nombre", "sala", "juego", "visible"}]) */
static Valor *fn_red_crear(Valor **a, int n) {
    int puerto = puerto_de(a, n, 0, "red.crear");
    if (!puerto) return valor_nulo();
    Valor *op = n > 1 ? a[1] : NULL, *v;
    static const char *const V[] = {"maximo", "nombre", "sala", "juego", "visible", NULL};
    char nombre[sizeof R.nombre], sala[sizeof R.sala], juego[sizeof R.nombre];
    if (!opciones(op, "red.crear", V) || !opcion_texto(op, "nombre", "red.crear", nombre) ||
        !opcion_texto(op, "sala", "red.crear", sala) || !opcion_texto(op, "juego", "red.crear", juego)) return valor_nulo();
    int maximo = 4, visible = 1;
    if ((v = opcion(op, "maximo"))) {
        if (v->tipo != VAL_NUMERO || v->numero < 2 || v->numero > MAX_JUGADORES || v->numero != (int)v->numero)
            return fallo("ErrorArgumento", "red.crear(): \"maximo\" son los jugadores que caben, de 2 a 16");
        maximo = (int)v->numero;
    }
    if ((v = opcion(op, "visible"))) {
        if (v->tipo != VAL_BOOLEANO) return fallo("ErrorTipo", "red.crear(): \"visible\" es verdadero o falso");
        visible = v->booleano;
    }
    empezar();
    if (!arrancar()) return fallo("ErrorJuego", "red.crear(): la red no está disponible");
    R.oye = oir(SOCK_STREAM, puerto);
    if (R.oye == NINGUNA) {
        char msg[200];
        snprintf(msg, sizeof msg, "red.crear(): no se puede usar el puerto %d (¿hay otra partida abierta en este aparato?)", puerto);
        return fallo("ErrorJuego", msg);
    }
    if (visible) R.avisos = oir(SOCK_DGRAM, puerto);                  /* si no se puede, solo que no sale en buscar() */
    static unsigned cuantas;
    R.clave = (unsigned)(reloj() * 1000003) ^ (++cuantas << 20) ^ (unsigned)(size_t)&cuantas;
    R.modo = ANFITRION; R.yo = 1; R.maximo = maximo; R.puerto = puerto;
    snprintf(R.nombre, sizeof R.nombre, "%s", nombre[0] ? nombre : "Jugador 1");
    snprintf(R.juego, sizeof R.juego, "%.64s", juego);
    snprintf(R.sala, sizeof R.sala, "%s", sala[0] ? sala : R.nombre);
    gente_entra(1, R.nombre);
    return valor_nulo();
}

/* unirse(direccion, puerto[, {"nombre", "juego"}]): no espera; el resultado llega por recibir() */
static Valor *fn_red_unirse(Valor **a, int n) {
    if (n < 1 || a[0]->tipo != VAL_TEXTO || !a[0]->texto[0] || strlen(a[0]->texto) > 253)
        return fallo("ErrorTipo", "red.unirse() espera la dirección de quien creó la partida, por ejemplo \"192.168.1.20\"");
    int puerto = puerto_de(a, n, 1, "red.unirse");
    if (!puerto) return valor_nulo();
    Valor *op = n > 2 ? a[2] : NULL;
    static const char *const V[] = {"nombre", "juego", NULL};
    char nombre[sizeof R.nombre], juego[sizeof R.nombre];
    if (!opciones(op, "red.unirse", V) || !opcion_texto(op, "nombre", "red.unirse", nombre) ||
        !opcion_texto(op, "juego", "red.unirse", juego)) return valor_nulo();
    empezar();
    if (!arrancar()) return fallo("ErrorJuego", "red.unirse(): la red no está disponible");
    char p[8];
    snprintf(p, sizeof p, "%d", puerto);
    struct addrinfo pista, *r = NULL;
    memset(&pista, 0, sizeof pista);
    pista.ai_family = AF_INET;
    pista.ai_socktype = SOCK_STREAM;
    snprintf(R.nombre, sizeof R.nombre, "%s", nombre);
    snprintf(R.juego, sizeof R.juego, "%.64s", juego);
    if (getaddrinfo(a[0]->texto, p, &pista, &r) != 0 || !r) { perdida("no encuentro esa dirección"); return valor_nulo(); }
    Par *q = &R.pares[0];
    q->c = socket(AF_INET, SOCK_STREAM, 0);
    int bien = q->c != NINGUNA && preparar(q->c);
    if (bien && connect(q->c, r->ai_addr, (Largo)r->ai_addrlen) != 0 && !ES_ESPERAR(ERROR_RED())) bien = 0;
    freeaddrinfo(r);
    if (!bien) { perdida("no hay ninguna partida en esa dirección"); return valor_nulo(); }
    R.modo = CONECTANDO;
    R.puerto = puerto;
    q->desde = q->visto = q->pulso = reloj();
    return valor_nulo();
}

static Valor *fn_red_estado(Valor **a, int n) {
    (void)a; (void)n;
    atender();
    return valor_texto(R.modo == ANFITRION ? "anfitrion" : R.modo == DENTRO ? "conectado" : R.modo == NADA ? "desconectado" : "conectando");
}
static Valor *fn_red_motivo(Valor **a, int n) { (void)a; (void)n; atender(); return valor_texto(R.motivo); }
static Valor *fn_red_yo(Valor **a, int n) { (void)a; (void)n; atender(); return R.yo ? valor_numero(R.yo) : valor_nulo(); }

static Valor *fn_red_jugadores(Valor **a, int n) {
    (void)a; (void)n;
    atender();
    Valor *l = valor_lista_crear();
    for (int i = 0; i < R.ngente; i++) {
        Valor *d = valor_diccionario_crear();
        valor_diccionario_agregar(d, "id", valor_numero(R.gente[i].id));
        valor_diccionario_agregar(d, "nombre", valor_texto(R.gente[i].nombre));
        lista_agregar(l, d);
    }
    return l;
}

/* enviar(datos[, a]): a todos los demás, o solo a ese jugador. Falso si no hay partida. */
static Valor *fn_red_enviar(Valor **a, int n) {
    if (n < 1) return fallo("ErrorArgumento", "red.enviar() espera los datos: un texto, un número, una lista o un diccionario");
    int destino = 0;
    if (n > 1 && a[1]->tipo != VAL_NULO) {
        if (a[1]->tipo != VAL_NUMERO || a[1]->numero < 1 || a[1]->numero > MAX_JUGADORES || a[1]->numero != (int)a[1]->numero)
            return fallo("ErrorArgumento", "red.enviar(): el destino es el número de un jugador (el \"id\" de red.jugadores())");
        destino = (int)a[1]->numero;
    }
    const char *mal = json_lo_que_no_cabe(a[0]);
    if (mal) {
        char msg[200];
        snprintf(msg, sizeof msg, "red.enviar(): no se puede enviar %s", mal);
        return fallo("ErrorTipo", msg);
    }
    atender();
    if (R.modo != ANFITRION && R.modo != DENTRO) return valor_booleano(0);
    char *j = json_de_valor(a[0], -1);
    size_t l = strlen(j);
    if (l > MAX_TRAMA - 2) {
        free(j);
        return fallo("ErrorJuego", "red.enviar(): cada mensaje mide como mucho 64 KB");
    }
    int ok = 1;
    if (destino == R.yo) suceso('M', R.yo, NULL, (unsigned char *)j, l);
    else if (R.modo == ANFITRION) {
        unsigned char de[1] = {1};
        if (!destino) a_todos(1, 'M', de, 1, j, l);
        else {
            ok = 0;
            for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++)
                if (R.pares[i].id == destino) { trama(&R.pares[i], 'M', de, 1, j, l); ok = 1; }
        }
        for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++) if (R.pares[i].id) empujar(&R.pares[i]);
    } else {
        unsigned char d[1] = {(unsigned char)destino};
        trama(&R.pares[0], 'M', d, 1, j, l);
        empujar(&R.pares[0]);
    }
    free(j);
    return valor_booleano(ok);
}

/* recibir(): lo siguiente que ha pasado, o nulo si no hay nada más */
static Valor *fn_red_recibir(Valor **a, int n) {
    (void)a; (void)n;
    atender();
    Suceso *s;
    while ((s = siguiente())) {
        Valor *datos = NULL;
        if (s->tipo == 'M') {
            datos = strlen(s->json) == s->largo ? json_a_valor(s->json) : NULL;
            if (!datos) { soltar(s); continue; }                    /* no es un mensaje de Lince: como si no llegara */
        }
        Valor *d = valor_diccionario_crear();
        valor_diccionario_agregar(d, "tipo", valor_texto(s->tipo == 'M' ? "mensaje" : s->tipo == 'E' ? "entra" : s->tipo == 'S' ? "sale" :
                                                         s->tipo == 'C' ? "conectado" : "fin"));
        if (s->de) valor_diccionario_agregar(d, "de", valor_numero(s->de));
        if (s->tipo == 'E' || s->tipo == 'S') valor_diccionario_agregar(d, "nombre", valor_texto(s->nombre));
        if (datos) valor_diccionario_agregar(d, "datos", datos);
        if (s->tipo == 'F') valor_diccionario_agregar(d, "motivo", valor_texto(R.motivo));
        soltar(s);
        return d;
    }
    return valor_nulo();
}

static Valor *fn_red_expulsar(Valor **a, int n) {
    if (n < 1 || a[0]->tipo != VAL_NUMERO) return fallo("ErrorTipo", "red.expulsar() espera el número de un jugador");
    atender();
    if (R.modo != ANFITRION) return fallo("ErrorJuego", "red.expulsar(): solo puede quien creó la partida");
    for (int i = 0; i < MAX_JUGADORES + MAX_ESPERANDO; i++)
        if (R.pares[i].id && R.pares[i].id == a[0]->numero) {
            const char *m = "te han sacado de la partida";
            trama(&R.pares[i], 'N', NULL, 0, m, strlen(m));
            echar(&R.pares[i]);
            return valor_booleano(1);
        }
    return valor_booleano(0);
}

static Valor *fn_red_cerrar(Valor **a, int n) {
    (void)a; (void)n;
    if (R.modo == ANFITRION) a_todos(1, 'N', NULL, 0, "quien creó la partida la ha cerrado", strlen("quien creó la partida la ha cerrado"));
    empezar();
    cerrar(&B.c);
    B.n = 0;
    return valor_nulo();
}

/* direccion(): la de este aparato en su red (no se envía nada: solo se mira por dónde saldría) */
static Valor *fn_red_direccion(Valor **a, int n) {
    (void)a; (void)n;
    if (!arrancar()) return valor_nulo();
    Conexion c = socket(AF_INET, SOCK_DGRAM, 0);
    if (c == NINGUNA) return valor_nulo();
    struct sockaddr_in d;
    memset(&d, 0, sizeof d);
    d.sin_family = AF_INET;
    d.sin_port = htons(9);
    inet_pton(AF_INET, "192.0.2.1", &d.sin_addr);                   /* una dirección de ejemplo, que no es de nadie */
    char t[48] = "";
    Largo l = sizeof d;
    if (connect(c, (struct sockaddr *)&d, sizeof d) == 0 && getsockname(c, (struct sockaddr *)&d, &l) == 0)
        inet_ntop(AF_INET, &d.sin_addr, t, sizeof t);
    cerrar_conexion(c);
    return t[0] && strcmp(t, "0.0.0.0") ? valor_texto(t) : valor_nulo();
}

/* buscar(puerto[, {"juego"}]): las partidas de la misma red (wifi o cable). Pregunta una vez por
   segundo y devuelve las que han contestado hace poco: se llama en cada fotograma. */
static Valor *fn_red_buscar(Valor **a, int n) {
    int puerto = puerto_de(a, n, 0, "red.buscar");
    if (!puerto) return valor_nulo();
    static const char *const V[] = {"juego", NULL};
    char juego[sizeof R.nombre];
    if (!opciones(n > 1 ? a[1] : NULL, "red.buscar", V) || !opcion_texto(n > 1 ? a[1] : NULL, "juego", "red.buscar", juego)) return valor_nulo();
    double t = reloj();
    juego[64] = '\0';
    if (B.c != NINGUNA && (B.puerto != puerto || strcmp(B.juego, juego))) { cerrar(&B.c); B.n = 0; }
    if (B.c == NINGUNA && arrancar()) {
        B.c = socket(AF_INET, SOCK_DGRAM, 0);
        int si = 1;
        if (B.c != NINGUNA && !preparar(B.c)) cerrar(&B.c);
        if (B.c != NINGUNA) setsockopt(B.c, SOL_SOCKET, SO_BROADCAST, (const char *)&si, sizeof si);
        B.puerto = puerto;
        snprintf(B.juego, sizeof B.juego, "%.64s", juego);
        B.preguntado = -10;
    }
    char m[512];
    if (B.c != NINGUNA && t - B.preguntado > 1) {
        B.preguntado = t;
        int l = snprintf(m, sizeof m, "%s?\n%.64s", VERSION_RED, juego);
        struct sockaddr_in d;
        memset(&d, 0, sizeof d);
        d.sin_family = AF_INET;
        d.sin_port = htons((unsigned short)puerto);
        d.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        sendto(B.c, m, l, 0, (struct sockaddr *)&d, sizeof d);
        d.sin_addr.s_addr = htonl(INADDR_LOOPBACK);                 /* y otra en este mismo aparato */
        sendto(B.c, m, l, 0, (struct sockaddr *)&d, sizeof d);
    }
    for (int vez = 0; B.c != NINGUNA && vez < 50; vez++) {
        struct sockaddr_in de;
        Largo ld = sizeof de;
        int k = (int)recvfrom(B.c, m, sizeof m - 1, 0, (struct sockaddr *)&de, &ld);
        if (k <= 0) break;
        m[k] = '\0';
        char cab[120];
        int l = snprintf(cab, sizeof cab, "%s!\n%.64s\n", VERSION_RED, juego), jug = 0, max = 0, usado = 0;
        unsigned clave = 0;
        if (strncmp(m, cab, (size_t)l) != 0 || sscanf(m + l, "%4d\n%4d\n%10u%n", &jug, &max, &clave, &usado) != 3 || m[l + usado] != '\n') continue;
        char ip[48] = "";
        inet_ntop(AF_INET, &de.sin_addr, ip, sizeof ip);
        int i = 0;
        while (i < B.n && B.s[i].clave != clave) i++;
        if (i == MAX_SALAS) continue;
        /* la de este mismo aparato contesta por dos sitios: se queda la dirección que vale para los demás */
        if (i == B.n || strncmp(ip, "127.", 4) != 0) snprintf(B.s[i].ip, sizeof B.s[i].ip, "%s", ip);
        if (i == B.n) B.n++;
        B.s[i].clave = clave;
        limpiar_nombre(m + l + usado + 1, strlen(m + l + usado + 1), B.s[i].sala);
        B.s[i].jugadores = jug; B.s[i].maximo = max; B.s[i].visto = t;
    }
    Valor *r = valor_lista_crear();
    for (int i = 0; i < B.n; i++) {
        if (t - B.s[i].visto > 4) { B.s[i] = B.s[--B.n]; i--; continue; }
        Valor *d = valor_diccionario_crear();
        valor_diccionario_agregar(d, "direccion", valor_texto(B.s[i].ip));
        valor_diccionario_agregar(d, "sala", valor_texto(B.s[i].sala));
        valor_diccionario_agregar(d, "jugadores", valor_numero(B.s[i].jugadores));
        valor_diccionario_agregar(d, "maximo", valor_numero(B.s[i].maximo));
        lista_agregar(r, d);
    }
    return r;
}

void cargar_red(Entorno *entorno) {
    FuncionNativa fns[] = {
        {"crear", fn_red_crear, -1},       {"unirse", fn_red_unirse, -1},     {"buscar", fn_red_buscar, -1},
        {"estado", fn_red_estado, 0},      {"motivo", fn_red_motivo, 0},      {"yo", fn_red_yo, 0},
        {"jugadores", fn_red_jugadores, 0}, {"enviar", fn_red_enviar, -1},    {"recibir", fn_red_recibir, 0},
        {"expulsar", fn_red_expulsar, 1},  {"cerrar", fn_red_cerrar, 0},      {"direccion", fn_red_direccion, 0},
    };
    registrar_modulo_diccionario(entorno, "red", fns, (int)(sizeof fns / sizeof fns[0]), NULL, NULL, 0);
}
