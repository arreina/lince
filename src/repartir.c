/*
 * 🐆 Lince — repartir.c
 * Prepara un juego para compartirlo (ver repartir.h).
 */

#ifndef _WIN32
#define _GNU_SOURCE          /* dlinfo */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/stat.h>
#include "repartir.h"
#include "empaquetado.h"
#include "interprete.h"
#include "escritorio.h"
#include "imagen.h"
#include "version.h"
#include "steam.h"
#include "plataforma.h"

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define CREAR_DIR(r) _mkdir(r)
#define SEP '\\'
#else
#include <dirent.h>
#include <dlfcn.h>
#include <unistd.h>
#ifdef __linux__
#include <link.h>
#endif
#define CREAR_DIR(r) mkdir(r, 0755)
#define SEP '/'
#endif

#if defined(_WIN32)
#define PLATAFORMA "windows"
#elif defined(__APPLE__)
#define PLATAFORMA "mac"
#else
#define PLATAFORMA "linux"
#endif

static int zip_de(const char *carpeta, const char *zip, const char *itch, int con_raiz);

/* ── Utilidades de archivos ── */

static int copiar(const char *de, const char *a, int ejecutable) {
    size_t largo = 0;
    char *c = interprete_leer_bytes(de, &largo);
    if (!c) return 0;
    FILE *f = fopen(a, "wb");
    if (!f) { free(c); return 0; }
    int ok = fwrite(c, 1, largo, f) == largo;
    ok = fclose(f) == 0 && ok;
    free(c);
#ifndef _WIN32
    if (ok) chmod(a, ejecutable ? 0755 : 0644);
#else
    (void)ejecutable;
#endif
    return ok;
}

static const char *base(const char *ruta) {
    const char *b = ruta;
    for (const char *p = ruta; *p; p++) if (*p == '/' || *p == '\\') b = p + 1;
    return b;
}

#ifdef _WIN32
static void directorio(const char *ruta, char *dir, size_t max) {
    snprintf(dir, max, "%s", ruta);
    char *b = (char *)base(dir);
    if (b > dir) b[-1] = '\0';
    else snprintf(dir, max, ".");
}
#endif

/* ── Windows: qué DLL importa un ejecutable o una DLL (formato PE) ──
   Sirve para llevarse también las DLL de las que depende SDL2.dll cuando no
   viene sola (por ejemplo la de MSYS2). Las del sistema no están en la
   carpeta de SDL y se saltan solas. */
#ifdef _WIN32
static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t le16(const unsigned char *p) { return (uint16_t)(p[0] | p[1] << 8); }

static int pe_importa(const char *ruta, char nombres[][96], int max) {
    size_t n = 0;
    unsigned char *d = (unsigned char *)interprete_leer_bytes(ruta, &n);
    if (!d) return 0;
    int cuantos = 0;
    if (n < 0x40 || d[0] != 'M' || d[1] != 'Z') goto fin;
    uint32_t pe = le32(d + 0x3c);
    if ((size_t)pe + 24 > n || memcmp(d + pe, "PE\0\0", 4) != 0) goto fin;
    uint16_t nsec = le16(d + pe + 6), tam_opc = le16(d + pe + 20);
    size_t opc = pe + 24;
    if (opc + tam_opc > n) goto fin;
    uint16_t magia = le16(d + opc);
    size_t dd = opc + (magia == 0x20b ? 112 : 96);
    if (dd + 16 > n) goto fin;
    uint32_t rva_imp = le32(d + dd + 8);
    size_t secs = opc + tam_opc;
    #define RVA_A_POS(rva, out) do { out = 0; \
        for (int s_ = 0; s_ < nsec; s_++) { const unsigned char *h_ = d + secs + 40 * s_; \
            if (secs + 40 * (size_t)(s_ + 1) > n) break; \
            uint32_t va_ = le32(h_ + 12), tam_ = le32(h_ + 16), raw_ = le32(h_ + 20); \
            if ((rva) >= va_ && (rva) < va_ + tam_) { out = raw_ + ((rva) - va_); break; } } } while (0)
    size_t pos;
    RVA_A_POS(rva_imp, pos);
    if (!pos) goto fin;
    for (; pos + 20 <= n && cuantos < max; pos += 20) {
        uint32_t rva_nombre = le32(d + pos + 12);
        if (!rva_nombre) break;
        size_t pn;
        RVA_A_POS(rva_nombre, pn);
        if (!pn || pn >= n) continue;
        snprintf(nombres[cuantos++], 96, "%.*s", (int)strnlen((const char *)d + pn, n - pn), (const char *)d + pn);
    }
    #undef RVA_A_POS
fin:
    free(d);
    return cuantos;
}
#endif

/* Copia SDL2 a 'carpeta'. Devuelve cuántos archivos copió (0: no se encontró) */
static int copiar_sdl(const char *carpeta) {
    int copiados = 0;
    char destino[2048];
#ifdef _WIN32
    HMODULE h = LoadLibraryA("SDL2.dll");
    if (!h) return 0;
    char ruta_sdl[MAX_PATH], dir_sdl[MAX_PATH];
    if (!GetModuleFileNameA(h, ruta_sdl, sizeof ruta_sdl)) return 0;
    directorio(ruta_sdl, dir_sdl, sizeof dir_sdl);
    /* Recorrido de dependencias: SDL2.dll y lo que importe que esté en su carpeta */
    char cola[64][96];
    int ncola = 1, i = 0;
    snprintf(cola[0], 96, "%s", base(ruta_sdl));
    for (; i < ncola; i++) {
        char origen[MAX_PATH + 100];
        snprintf(origen, sizeof origen, "%s\\%s", dir_sdl, cola[i]);
        if (GetFileAttributesA(origen) == INVALID_FILE_ATTRIBUTES) continue;
        snprintf(destino, sizeof destino, "%s\\%s", carpeta, cola[i]);
        if (!copiar(origen, destino, 0)) continue;
        copiados++;
        printf("   + %s\n", cola[i]);
        char deps[64][96];
        int nd = pe_importa(origen, deps, 64);
        for (int k = 0; k < nd && ncola < 64; k++) {
            int esta = 0;
            for (int j = 0; j < ncola; j++) if (_stricmp(cola[j], deps[k]) == 0) esta = 1;
            if (!esta) snprintf(cola[ncola++], 96, "%s", deps[k]);
        }
    }
#elif defined(__linux__) && !defined(__ANDROID__)
    void *h = dlopen("libSDL2-2.0.so.0", RTLD_NOW);
    if (!h) return 0;
    struct link_map *lm = NULL;
    if (dlinfo(h, RTLD_DI_LINKMAP, &lm) == 0 && lm && lm->l_name && lm->l_name[0]) {
        snprintf(destino, sizeof destino, "%s/libSDL2-2.0.so.0", carpeta);
        if (copiar(lm->l_name, destino, 0)) { copiados++; printf("   + libSDL2-2.0.so.0\n"); }
    }
#else
    (void)carpeta; (void)destino;
#endif
    return copiados;
}

static void escribir_leeme(const char *carpeta, const char *exe, int hay_sdl, int windows, const char *unico) {
    char ruta[2048];
    snprintf(ruta, sizeof ruta, "%s%cLEEME.txt", carpeta, SEP);
    FILE *f = fopen(ruta, "wb");
    if (!f) return;
    const char *nl = windows ? "\r\n" : "\n";
    fprintf(f, "Juego hecho con Lince (https://arreina.github.io/lince)%s%s", nl, nl);
    if (windows) {
        fprintf(f, "Para jugar: haz doble clic en %s.%s", exe, nl);
        fprintf(f, "Deja las DLL en la misma carpeta que el juego.%s", nl);
        if (unico) fprintf(f, "%sPara instalarlo, con su acceso en el menú Inicio: %s.%s", nl, unico, nl);
    } else {
        fprintf(f, "Para jugar: haz doble clic en %s o, en una terminal, ./%s%s", exe, exe, nl);
        if (hay_sdl)
            fprintf(f, "%sSi no se abre la ventana, instala SDL2 (en Debian/Ubuntu:%s"
                       "sudo apt install libsdl2-2.0-0). El juego usa la del sistema si la%s"
                       "hay, y si no la que va en esta carpeta.%s", nl, nl, nl, nl);
        else
            fprintf(f, "%sHace falta SDL2 (en Debian/Ubuntu: sudo apt install libsdl2-2.0-0).%s", nl, nl);
        if (unico) fprintf(f, "%sTodo en un solo archivo, que se pone en el menú de aplicaciones: %s.%s", nl, unico, nl);
    }
    fclose(f);
}

/* El nombre que ve el jugador sin --nombre: el del archivo sin los números
   del principio (01_pong → pong) */
static void nombre_de_archivo(const char *archivo, char *out, size_t max) {
    char b[512];
    snprintf(b, sizeof b, "%s", base(archivo));
    char *punto = strrchr(b, '.');
    if (punto) *punto = '\0';
    const char *p = b;
    while ((*p >= '0' && *p <= '9') || *p == '_') p++;
    snprintf(out, max, "%s", *p ? p : b);
}

/* El id (carpetas, el registro de Windows, el .desktop): el nombre en
   minúsculas, sin tildes y con guiones (La Piedra del Lince → la-piedra-del-lince) */
static void id_de_nombre(const char *nombre, char *out, size_t max) {
    static const char *const TILDES[][2] = {{"á", "a"}, {"é", "e"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ü", "u"},
        {"ñ", "n"}, {"Á", "a"}, {"É", "e"}, {"Í", "i"}, {"Ó", "o"}, {"Ú", "u"}, {"Ü", "u"}, {"Ñ", "n"}, {"ç", "c"},
        {"Ç", "c"}, {"à", "a"}, {"è", "e"}, {"ò", "o"}};
    size_t k = 0;
    int guion = 0;
    for (const char *c = nombre; *c && k + 2 < max; ) {
        char sale = 0;
        size_t salto = 1;
        if ((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) sale = *c;
        else if (*c >= 'A' && *c <= 'Z') sale = (char)(*c + 32);
        else
            for (size_t t = 0; t < sizeof TILDES / sizeof TILDES[0]; t++)
                if (!strncmp(c, TILDES[t][0], strlen(TILDES[t][0]))) { sale = TILDES[t][1][0]; salto = strlen(TILDES[t][0]); break; }
        c += salto;
        if (sale) {
            if (guion && k > 0) out[k++] = '-';
            out[k++] = sale;
            guion = 0;
        } else guion = 1;
    }
    out[k] = '\0';
    if (!k) snprintf(out, max, "juego");
}

/* El nombre como nombre de archivo: sin lo que no puede llevar en Windows */
static void nombre_archivo(const char *nombre, char *out, size_t max) {
    size_t k = 0;
    for (const char *c = nombre; *c && k + 1 < max; c++)
        if (!strchr("<>:\"/\\|?*", *c) && (unsigned char)*c >= 32) out[k++] = *c;
    while (k > 0 && (out[k - 1] == ' ' || out[k - 1] == '.')) k--;
    out[k] = '\0';
    if (!k) snprintf(out, max, "juego");
}

/* El icono, como PNG de 256×256 (para meterlo dentro y ponerlo en el .exe) */
static unsigned char *icono_256(const char *ruta, unsigned char **rgba, size_t *largo) {
    size_t n = 0;
    char *bytes = interprete_leer_bytes(ruta, &n);
    if (!bytes) { fprintf(stderr, "\n❌ No se puede leer el icono '%s'.\n\n", ruta); return NULL; }
    int w, h;
    const char *por = NULL;
    unsigned char *px = imagen_decodificar((const unsigned char *)bytes, n, &w, &h, &por);
    free(bytes);
    if (!px) { fprintf(stderr, "\n❌ El icono '%s' no es una imagen que entienda (%s).\n\n", ruta, por ? por : "?"); return NULL; }
    if (w < 16 || h < 16) { free(px); fprintf(stderr, "\n❌ El icono '%s' es demasiado pequeño (mide %dx%d).\n\n", ruta, w, h); return NULL; }
    unsigned char *t = malloc(256 * 256 * 4);
    if (!t) { free(px); return NULL; }
    escritorio_escalar(px, w, h, 256, t);
    free(px);
    unsigned char *png = imagen_png(t, 256, 256, largo);
    if (!png) { free(t); return NULL; }
    *rgba = t;
    return png;
}

/* Un ejecutable de Mac: de un procesador o con los dos dentro */
static int es_mach(const unsigned char *d) {
    return !memcmp(d, "\xCA\xFE\xBA\xBE", 4) || !memcmp(d, "\xCF\xFA\xED\xFE", 4);
}

/* ── El Lince de otro sistema (para hacer el juego de Windows desde Linux, o al revés) ──
   Se busca en LINCE_WINDOWS / LINCE_LINUX (el ejecutable o su carpeta), en
   la carpeta lince-windows / lince-linux junto a este lince y en
   ~/.lince/windows / ~/.lince/linux. Es lo que hay dentro de las descargas
   de cada versión. */
static int buscar_lince_para(const char *para, char *exe, size_t max) {
    int windows = !strcmp(para, "windows"), mac = !strcmp(para, "mac");
    const char *nombre = windows ? "lince.exe" : "lince";
    char candidatos[4][1200];
    int n = 0;
    const char *e = getenv(windows ? "LINCE_WINDOWS" : mac ? "LINCE_MAC" : "LINCE_LINUX");
    if (e && e[0]) snprintf(candidatos[n++], sizeof candidatos[0], "%s", e);
    char yo[1024];
    if (empaquetado_ruta_ejecutable(yo, sizeof yo)) {
        char *b = (char *)base(yo);
        *b = '\0';
        snprintf(candidatos[n++], sizeof candidatos[0], "%slince-%s", yo, para);
    }
    const char *casa = getenv("HOME");
    if (!casa || !casa[0]) casa = getenv("USERPROFILE");
    if (casa) snprintf(candidatos[n++], sizeof candidatos[0], "%s/.lince/%s", casa, para);
    for (int i = 0; i < n; i++) {
        struct stat st;
        if (stat(candidatos[i], &st) != 0) continue;
        if (st.st_mode & S_IFDIR) snprintf(exe, max, "%s%c%s", candidatos[i], SEP, nombre);
        else snprintf(exe, max, "%s", candidatos[i]);
        size_t largo = 0;
        unsigned char *d = (unsigned char *)interprete_leer_bytes(exe, &largo);
        if (!d) continue;
        int bien = largo > 4 && (windows ? d[0] == 'M' && d[1] == 'Z' : mac ? es_mach(d) : !memcmp(d, "\x7f" "ELF", 4));
        int misma = 0;                                   /* ¿de esta misma versión? */
        size_t lv = strlen(LINCE_VERSION);
        for (size_t k = 0; bien && !misma && k + lv + 1 < largo; k++)
            misma = d[k] == LINCE_VERSION[0] && !memcmp(d + k, LINCE_VERSION, lv) && d[k + lv] == '\0';
        free(d);
        if (!bien) continue;
        if (!misma) printf("⚠  %s no parece de Lince %s: mejor el de esta misma versión.\n", exe, LINCE_VERSION);
        return 1;
    }
    const char *sistema = windows ? "Windows" : mac ? "Mac" : "Linux";
    fprintf(stderr, "\n❌ Para hacer el juego de %s desde aquí hace falta el Lince de %s de esta versión:\n"
                    "   descarga lince-%s-%s.%s de https://github.com/arreina/lince/releases,\n"
                    "   descomprímelo y pon su carpeta en ~/.lince/%s (o di dónde está con %s=carpeta).\n\n",
            sistema, sistema, LINCE_VERSION, para, windows || mac ? "zip" : "tar.gz", para,
            windows ? "LINCE_WINDOWS" : mac ? "LINCE_MAC" : "LINCE_LINUX");
    return 0;
}

/* SDL2 de otro sistema: lo que haya junto a ese Lince (en Windows, todas sus DLL) */
static int copiar_sdl_de(const char *exe, const char *carpeta, int windows) {
    char dir[1200];
    snprintf(dir, sizeof dir, "%s", exe);
    char *b = (char *)base(dir);
    if (b > dir) b[-1] = '\0'; else snprintf(dir, sizeof dir, ".");
    int copiados = 0;
#ifdef _WIN32
    char patron[1300];
    snprintf(patron, sizeof patron, "%s\\%s", dir, windows ? "*.dll" : "libSDL2-2.0.so.0");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(patron, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            char de[2600], a[2600];
            snprintf(de, sizeof de, "%s\\%s", dir, fd.cFileName);
            snprintf(a, sizeof a, "%s\\%s", carpeta, fd.cFileName);
            if (copiar(de, a, 0)) { copiados++; printf("   + %s\n", fd.cFileName); }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    DIR *d = opendir(dir);
    struct dirent *e;
    while (d && (e = readdir(d)) != NULL) {
        size_t l = strlen(e->d_name);
        int vale = windows ? l > 4 && !strcasecmp(e->d_name + l - 4, ".dll") : !strcmp(e->d_name, "libSDL2-2.0.so.0");
        if (!vale) continue;
        char de[2600], a[2600];
        snprintf(de, sizeof de, "%s/%s", dir, e->d_name);
        snprintf(a, sizeof a, "%s/%s", carpeta, e->d_name);
        if (copiar(de, a, 0)) { copiados++; printf("   + %s\n", e->d_name); }
    }
    if (d) closedir(d);
#endif
    return copiados;
}

/* Un .exe recién hecho: su icono y sin consola (es un juego, no un programa de terminal) */
static void retocar_exe(const char *ruta, const unsigned char *rgba) {
    size_t largo = 0;
    unsigned char *d = (unsigned char *)interprete_leer_bytes(ruta, &largo);
    if (!d) return;
    escritorio_pe_sin_consola(d, largo);
    if (rgba && !escritorio_pe_icono(d, largo, rgba, 256, 256))
        printf("⚠  Este Lince para Windows no tiene sitio para el icono (es anterior a la 2.7): el juego lleva el de siempre.\n");
    FILE *f = fopen(ruta, "wb");
    if (f) { fwrite(d, 1, largo, f); fclose(f); }
    free(d);
}

/* Las DLL (Windows) o SDL2 (Linux) de la carpeta, dentro del archivo único */
static void meter_bibliotecas(const char *carpeta, int windows) {
#ifdef _WIN32
    char patron[1300];
    snprintf(patron, sizeof patron, "%s\\%s", carpeta, windows ? "*.dll" : "libSDL2-2.0.so.0");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(patron, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const char *n = fd.cFileName;
#else
    DIR *d = opendir(carpeta);
    struct dirent *e;
    while (d && (e = readdir(d)) != NULL) {
        const char *n = e->d_name;
        size_t l = strlen(n);
        if (windows ? !(l > 4 && !strcasecmp(n + l - 4, ".dll")) : strcmp(n, "libSDL2-2.0.so.0") != 0) continue;
#endif
        char r[2600], clave[400];
        snprintf(r, sizeof r, "%s%c%s", carpeta, SEP, n);
        snprintf(clave, sizeof clave, "%s%s", windows ? "lince:dll/" : "lince:sdl/", n);
        size_t largo = 0;
        char *datos = interprete_leer_bytes(r, &largo);
        if (datos) { empaquetado_poner_dato(clave, datos, largo); free(datos); }
#ifdef _WIN32
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    }
    if (d) closedir(d);
#endif
}

/* ── La web: una carpeta (y su .zip) para subir, y el juego en un solo .html ──
   Lince va compilado para el navegador en la carpeta lince-web (lince.js,
   lince.wasm y pagina.html; ver web/construir.sh). Se busca en LINCE_WEB, junto
   a este lince y en ~/.lince/web. */
static int buscar_lince_web(char *dir, size_t max) {
    char candidatos[3][1200];
    int n = 0;
    const char *e = getenv("LINCE_WEB");
    if (e && e[0]) snprintf(candidatos[n++], sizeof candidatos[0], "%s", e);
    char yo[1024];
    if (empaquetado_ruta_ejecutable(yo, sizeof yo)) {
        *(char *)base(yo) = '\0';
        snprintf(candidatos[n++], sizeof candidatos[0], "%slince-web", yo);
    }
    const char *casa = getenv("HOME");
    if (!casa || !casa[0]) casa = getenv("USERPROFILE");
    if (casa) snprintf(candidatos[n++], sizeof candidatos[0], "%s/.lince/web", casa);
    for (int i = 0; i < n; i++) {
        char r[1300];
        struct stat st;
        snprintf(r, sizeof r, "%s/lince.wasm", candidatos[i]);
        if (stat(r, &st) != 0) continue;
        snprintf(dir, max, "%s", candidatos[i]);
        snprintf(r, sizeof r, "%s/version.txt", dir);
        size_t l = 0, lv = strlen(LINCE_VERSION);
        char *v = interprete_leer_bytes(r, &l);
        if (!v || l < lv || memcmp(v, LINCE_VERSION, lv) != 0 || (l > lv && v[lv] > ' '))
            printf("⚠  %s no es de Lince %s: mejor el de esta misma versión.\n", dir, LINCE_VERSION);
        free(v);
        return 1;
    }
    fprintf(stderr, "\n❌ Para hacer el juego de la web hace falta la carpeta lince-web, que viene con cada\n"
                    "   versión de Lince: descarga lince-%s-web.zip de https://github.com/arreina/lince/releases,\n"
                    "   descomprímelo y pon la carpeta junto a lince o en ~/.lince/web (o di dónde está con LINCE_WEB=carpeta).\n\n",
            LINCE_VERSION);
    return 0;
}

static void a_html(const char *t, char *out, size_t max) {
    size_t k = 0;
    for (; *t && k + 8 < max; t++) {
        const char *s = *t == '<' ? "&lt;" : *t == '>' ? "&gt;" : *t == '&' ? "&amp;" : *t == '"' ? "&quot;" : NULL;
        if (s) { memcpy(out + k, s, strlen(s)); k += strlen(s); }
        else out[k++] = *t;
    }
    out[k] = '\0';
}

static void en_base64(FILE *f, const unsigned char *d, size_t n) {
    static const char L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (size_t i = 0; i < n; i += 3) {
        unsigned v = (unsigned)d[i] << 16 | (i + 1 < n ? (unsigned)d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        fputc(L[v >> 18], f);
        fputc(L[(v >> 12) & 63], f);
        fputc(i + 1 < n ? L[(v >> 6) & 63] : '=', f);
        fputc(i + 2 < n ? L[v & 63] : '=', f);
    }
}

typedef struct { const char *nombre; unsigned char *datos; size_t largo; } ParteWeb;

/* La página, con los {{HUECOS}} puestos; con 'dentro', también los archivos */
static int escribir_pagina(const char *ruta, const char *plantilla, const char *visible, const char *id,
                           const unsigned char *icono, size_t largo_icono, const ParteWeb *partes, int dentro) {
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "\n❌ No se pudo crear '%s'.\n\n", ruta); return 0; }
    char nombre[1600];
    a_html(visible, nombre, sizeof nombre);
    for (const char *p = plantilla; *p; ) {
        const char *fin = p[0] == '{' && p[1] == '{' ? strstr(p, "}}") : NULL;
        if (!fin) { fputc(*p++, f); continue; }
        size_t l = (size_t)(fin - p) - 2;
        #define ES(t) (l == strlen(t) && !memcmp(p + 2, t, l))
        if (ES("NOMBRE")) fputs(nombre, f);
        else if (ES("ID")) fputs(id, f);
        else if (ES("VERSION")) fputs(LINCE_VERSION, f);
        else if (ES("TAM_WASM")) fprintf(f, "%zu", partes[1].largo);
        else if (ES("TAM_JUEGO")) fprintf(f, "%zu", partes[2].largo);
        else if ((ES("ICONO") || ES("IMAGEN")) && icono) {
            fputs(ES("ICONO") ? "<link rel=\"icon\" type=\"image/png\" href=\"" : "<img alt=\"\" src=\"", f);
            if (dentro) { fputs("data:image/png;base64,", f); en_base64(f, icono, largo_icono); }
            else fputs("icono.png", f);
            fputs("\">", f);
        } else if (ES("ICONO")) fputs("<link rel=\"icon\" href=\"data:,\">", f);
        else if (ES("DATOS") && dentro)
            for (int i = 0; i < 3; i++) {
                fprintf(f, "<script type=\"text/plain\" id=\"dato-%s\">", partes[i].nombre);
                en_base64(f, partes[i].datos, partes[i].largo);
                fputs("</script>\n", f);
            }
        #undef ES
        p = fin + 2;
    }
    int ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

static int poner_archivo(const char *ruta, const void *datos, size_t n) {
    FILE *f = fopen(ruta, "wb");
    int ok = f && fwrite(datos, 1, n, f) == n;
    if (f) ok = fclose(f) == 0 && ok;
    return ok;
}

/* ── Steam ──
   La biblioteca de Steamworks de ese sistema, junto al ejecutable: se busca en
   el SDK que descargó quien hace el juego (LINCE_STEAMWORKS, ~/.lince/steam, o
   la carpeta steam junto al juego). Nunca va con Lince. */
static int copiar_steam(const char *sistema, const char *carpeta) {
    const char *en_sdk, *nombre = steam_biblioteca(sistema, &en_sdk);
    const char *casa = getenv("HOME"), *e = getenv("LINCE_STEAMWORKS");
    if (!casa || !casa[0]) casa = getenv("USERPROFILE");
    char dirs[3][1100], de[2400], a[2400];
    int n = 0;
    if (e && *e) snprintf(dirs[n++], sizeof dirs[0], "%s", e);
    snprintf(dirs[n++], sizeof dirs[0], "steam");
    if (casa) snprintf(dirs[n++], sizeof dirs[0], "%s/.lince/steam", casa);
    snprintf(a, sizeof a, "%s%c%s", carpeta, SEP, nombre);
    for (int i = 0; i < n; i++) {
        const char *const DONDE[] = {"", "sdk/", NULL};
        for (int k = 0; DONDE[k]; k++) {
            snprintf(de, sizeof de, "%s/%s%s/%s", dirs[i], DONDE[k], en_sdk, nombre);
            if (copiar(de, a, 0)) { printf("   + %s\n", nombre); return 1; }
        }
        snprintf(de, sizeof de, "%s/%s", dirs[i], nombre);
        if (copiar(de, a, 0)) { printf("   + %s\n", nombre); return 1; }
    }
    fprintf(stderr, "\n❌ Falta %s, la biblioteca de Steamworks para este sistema.\n"
                    "   Descarga el SDK de https://partner.steamgames.com (con tu cuenta de desarrollador),\n"
                    "   descomprímelo y pon su carpeta en ~/.lince/steam (o di dónde está con LINCE_STEAMWORKS=carpeta).\n\n", nombre);
    return 0;
}

/* Los logros que da el juego: los textos de lograr("...") y progreso("...") */
static void logros_de(const char *codigo, FILE *f, int *van) {
    static const char *const FN[] = {".lograr(\"", ".progreso(\"", NULL};
    for (int k = 0; FN[k]; k++)
        for (const char *p = codigo; (p = strstr(p, FN[k])) != NULL; ) {
            p += strlen(FN[k]);
            size_t l = strcspn(p, "\"\n");
            if (p[l] != '"' || !l || memchr(p, '{', l)) continue;
            int repetido = 0;
            char busca[200];
            for (int q = 0; FN[q] && l < 120 && !repetido; q++) {
                snprintf(busca, sizeof busca, "%s%.*s\"", FN[q], (int)l, p);
                const char *antes = strstr(codigo, busca);
                repetido = antes && antes + strlen(FN[q]) < p;
            }
            if (!repetido) { fprintf(f, "       %.*s\n", (int)l, p); (*van)++; }
        }
}

/* Lo que pide steamcmd para subir el juego, con un almacén (depot) por sistema
   de los que ya estén repartidos: el número de la app más 1, 2 y 3 */
static int escribir_steam(const char *archivo, const char *carpeta, const char *visible, const char *id, const char *app) {
    static const char *const SIS[] = {"windows", "linux", "mac"};
    char abs[2400], raiz[1100], r[2400];
    size_t l = strlen(carpeta);
    snprintf(raiz, sizeof raiz, "%s", carpeta);
    for (int i = 0; i < 3; i++) {
        size_t ls = strlen(SIS[i]);
        if (l > ls && !strcmp(raiz + l - ls, SIS[i])) raiz[l - ls] = '\0';
    }
    long num = atol(app);
    snprintf(r, sizeof r, "%ssteam.vdf", raiz);
    FILE *f = fopen(r, "wb");
    if (!f) return 0;
    fprintf(f, "\"AppBuild\"\n{\n\t\"AppID\" \"%s\"\n\t\"Desc\" \"Lince\"\n\t\"BuildOutput\" \"steam-registro\"\n\t\"Depots\"\n\t{\n", app);
    for (int i = 0; i < 3; i++) {
        struct stat st;
        char c[1200];
        snprintf(c, sizeof c, "%s%s", raiz, SIS[i]);
        if (stat(c, &st) != 0) continue;
#ifdef _WIN32
        if (!_fullpath(abs, c, sizeof abs)) snprintf(abs, sizeof abs, "%s", c);
#else
        char *t = realpath(c, NULL);
        snprintf(abs, sizeof abs, "%s", t ? t : c);
        free(t);
#endif
        fprintf(f, "\t\t\"%ld\"\n\t\t{\n\t\t\t\"ContentRoot\" \"", num + i + 1);
        for (const char *p = abs; *p; p++) { if (*p == '\\' || *p == '"') fputc('\\', f); fputc(*p, f); }
        fprintf(f, "\"\n\t\t\t\"FileMapping\" { \"LocalPath\" \"*\" \"DepotPath\" \".\" \"recursive\" \"1\" }\n"
                   "\t\t\t\"FileExclusion\" \"LEEME.txt\"\n\t\t}\n");
        printf("   · almacén %ld: %s\n", num + i + 1, c);
    }
    fprintf(f, "\t}\n}\n");
    if (fclose(f) != 0) return 0;
    char g[2400];
    snprintf(g, sizeof g, "%ssteam.txt", raiz);
    f = fopen(g, "wb");
    if (!f) return 0;
    char entera[2400];                       /* steamcmd quiere la ruta completa */
#ifdef _WIN32
    if (!_fullpath(entera, r, sizeof entera)) snprintf(entera, sizeof entera, "%s", r);
#else
    char *te = realpath(r, NULL);
    snprintf(entera, sizeof entera, "%s", te ? te : r);
    free(te);
#endif
    fprintf(f, "Subir «%s» a Steam (app %s)\n\n", visible, app);
    fprintf(f, "1. Una vez, en https://partner.steamgames.com, en tu juego:\n"
               "   - SteamPipe > Depots: un almacén por sistema: %ld (Windows), %ld (Linux) y %ld (Mac), cada uno con su\n"
               "     sistema operativo.\n"
               "   - Installation > General: qué se abre en cada sistema:\n"
               "       Windows  %s.exe\n       Linux    %s\n       Mac      %s.app\n",
            num + 1, num + 2, num + 3, visible, visible, visible);
    fprintf(f, "   - Steam Cloud, para que las partidas vayan de un ordenador a otro, sin tocar el código. Una sola ruta:\n"
               "       Root WinAppDataRoaming, Subdirectory Lince/%s, Pattern *.json, OS: All OSes\n"
               "     y dos Root Overrides de WinAppDataRoaming, con «Replace Path» marcado:\n"
               "       Linux -> LinuxXdgDataHome, lince/%s\n"
               "       macOS -> MacAppSupport, Lince/%s\n"
               "     (100 archivos y 10 MB por jugador van sobrados)\n", id, id, id);
    fprintf(f, "   - Stats & Achievements > Achievements: los logros que da el código, con este nombre (API Name):\n");
    int van = 0;
    char *codigo = interprete_leer_fuente(archivo);
    if (codigo) { logros_de(codigo, f, &van); free(codigo); }
    if (!van) fprintf(f, "       (ninguno en %s: se dan con steam.lograr(\"NOMBRE\"))\n", base(archivo));
    snprintf(g, sizeof g, "%smac", raiz);
    struct stat stm;
    if (stat(g, &stm) == 0)
        fprintf(f, "   - Mac: Steam pide que la .app esté notarizada por Apple, y eso necesita una cuenta de desarrollador de\n"
                   "     Apple, de pago. Sin ella, publícalo para Windows y Linux.\n");
    snprintf(g, sizeof g, "%ssteam.txt", raiz);
    fprintf(f, "   - Publish, para que lo anterior valga.\n\n"
               "2. Cada vez que cambie el juego: repártelo otra vez para cada sistema y súbelo:\n\n"
               "       steamcmd +login TU_USUARIO +run_app_build \"%s\" +quit\n\n"
               "   (steamcmd está en la carpeta tools/ContentBuilder del SDK)\n"
               "   Luego, en SteamPipe > Builds, pon esa versión en la rama default.\n\n", entera);
    fprintf(f, "Para probar los logros antes de subirlo: pon un archivo steam_appid.txt con %s junto al .lince (y la\n"
               "biblioteca de Steamworks), abre Steam y juega. No lo metas en lo que subes.\n", app);
    if (fclose(f) != 0) return 0;
    printf("   + %s\n   + %s: qué hay que poner en la web de Steam, paso a paso\n", r, g);
    return 1;
}

/* ── Mac: Nombre.app ──
   El ejecutable va sin tocar, con su firma, y el juego aparte, en
   Contents/Resources (ver empaquetado_cargar). Se puede hacer desde cualquier
   sistema; en un Mac, además, se firma entera. */
static int repartir_mac(const char *archivo, const char *carpeta, const char *visible, const char *id, const char *fichero, const char *lince,
                        const unsigned char *icono, size_t largo_icono, const char *const *extras, int num_extras, const char *steam) {
    static const char *const SUB[] = {"", "/Contents", "/Contents/MacOS", "/Contents/Resources", "/Contents/Frameworks", NULL};
    char app[1500], r[2400], dir[1300], yo[1300];
    snprintf(app, sizeof app, "%s/%s.app", carpeta, fichero);
    for (int i = 0; SUB[i]; i++) { snprintf(r, sizeof r, "%s%s", app, SUB[i]); CREAR_DIR(r); }

    /* el ejecutable y SDL2 */
    if (lince[0]) snprintf(yo, sizeof yo, "%s", lince);
    else if (!empaquetado_ruta_ejecutable(yo, sizeof yo)) return 1;
    snprintf(r, sizeof r, "%s/Contents/MacOS/juego", app);
    if (!copiar(yo, r, 1)) { fprintf(stderr, "\n❌ No se pudo crear '%s'.\n\n", r); return 1; }
    snprintf(dir, sizeof dir, "%s", yo);
    *(char *)base(dir) = '\0';
    const char *const SDL[] = {"libSDL2.dylib", "libSDL2-2.0.0.dylib", NULL};
    const char *const DONDE[] = {"", "/opt/homebrew/lib/", "/usr/local/lib/", NULL};
    int hay_sdl = 0;
    for (int d = 0; DONDE[d] && !hay_sdl; d++)
        for (int i = 0; SDL[i] && !hay_sdl; i++) {
            char de[1500];
            if (d && lince[0]) continue;                       /* la de otro sistema, solo junto a su lince */
            snprintf(de, sizeof de, "%s%s", d ? DONDE[d] : dir, SDL[i]);
            snprintf(r, sizeof r, "%s/Contents/Frameworks/libSDL2.dylib", app);
            hay_sdl = copiar(de, r, 1);
        }

    /* el juego */
    char *meta = escritorio_paquete_texto("carpeta", visible, id);
    if (meta) empaquetado_poner_dato("lince:paquete", meta, strlen(meta));
    free(meta);
    if (icono) empaquetado_poner_dato("lince:icono.png", (const char *)icono, largo_icono);
    snprintf(r, sizeof r, "%s/Contents/Resources/juego.paq", app);
    if (empaquetado_crear_datos(archivo, r, extras, num_extras) != 0) return 1;

    /* el icono (.icns con el PNG de 256) y la ficha */
    size_t li = 0;
    const unsigned char *png = icono ? icono : escritorio_icono(&li);
    if (icono) li = largo_icono;
    if (png && li) {
        unsigned char *ic = malloc(li + 16);
        if (ic) {
            size_t t = li + 16, p = li + 8;
            const unsigned char cab[16] = {'i', 'c', 'n', 's', (unsigned char)(t >> 24), (unsigned char)(t >> 16), (unsigned char)(t >> 8), (unsigned char)t,
                                           'i', 'c', '0', '8', (unsigned char)(p >> 24), (unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p};
            memcpy(ic, cab, 16);
            memcpy(ic + 16, png, li);
            snprintf(r, sizeof r, "%s/Contents/Resources/icono.icns", app);
            poner_archivo(r, ic, t);
            free(ic);
        }
    }
    char nombre[1600];
    a_html(visible, nombre, sizeof nombre);
    snprintf(r, sizeof r, "%s/Contents/Info.plist", app);
    FILE *f = fopen(r, "wb");
    if (!f) return 1;
    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
               "<plist version=\"1.0\"><dict>\n"
               "<key>CFBundleName</key><string>%s</string>\n<key>CFBundleDisplayName</key><string>%s</string>\n"
               "<key>CFBundleIdentifier</key><string>org.lince.%s</string>\n"
               "<key>CFBundleExecutable</key><string>juego</string>\n<key>CFBundleIconFile</key><string>icono</string>\n"
               "<key>CFBundlePackageType</key><string>APPL</string>\n<key>CFBundleInfoDictionaryVersion</key><string>6.0</string>\n"
               "<key>CFBundleShortVersionString</key><string>1.0</string>\n<key>CFBundleVersion</key><string>1</string>\n"
               "<key>LSMinimumSystemVersion</key><string>11.0</string>\n"
               "<key>LSApplicationCategoryType</key><string>public.app-category.games</string>\n"
               "<key>NSHighResolutionCapable</key><true/>\n</dict></plist>\n", nombre, nombre, id);
    if (fclose(f) != 0) return 1;
    if (steam) {
        snprintf(r, sizeof r, "%s/Contents/Frameworks", app);
        if (!copiar_steam("mac", r)) return 1;
    }
    printf("   + %s.app\n", fichero);
    int firmada = 0;
#ifdef __APPLE__
    char orden[3200], q[2800];
    snprintf(orden, sizeof orden, "codesign --force --deep --sign - %s 2>/dev/null", lince_comillas(app, q, sizeof q));
    firmada = system(orden) == 0;
#endif
    snprintf(r, sizeof r, "%s/LEEME.txt", carpeta);
    f = fopen(r, "wb");
    if (f) {
        fprintf(f, "Juego hecho con Lince (https://arreina.github.io/lince)\n\n"
                   "Para jugar: doble clic en %s.app (macOS 11 o más nuevo, con Intel o con Apple).\n\n"
                   "La primera vez, macOS avisa de que no conoce a quien lo hizo. Para abrirlo:\n"
                   "Ajustes del Sistema > Privacidad y seguridad > «Abrir igualmente».\n"
                   "Si dice que está dañado, abre la app Terminal, escribe  xattr -cr  y un espacio,\n"
                   "arrastra encima %s.app y pulsa Intro.\n", fichero, fichero);
        fclose(f);
        printf("   + LEEME.txt\n");
    }
    if (!hay_sdl) printf("\n⚠  No se encontró SDL2 (libSDL2.dylib) junto a ese Lince, así que no va dentro:\n"
                         "   quien juegue necesitará instalarla (brew install sdl2).\n");
    (void)firmada;
    return 0;
}

static int repartir_web(const char *archivo, const char *carpeta, const char *visible, const char *id, const char *fichero,
                        const unsigned char *icono, size_t largo_icono, const char *const *extras, int num_extras) {
    char dir[1300], r[2700];
    if (!buscar_lince_web(dir, sizeof dir)) return 1;
    ParteWeb partes[3] = {{"lince.js", NULL, 0}, {"lince.wasm", NULL, 0}, {"juego.paq", NULL, 0}};
    snprintf(r, sizeof r, "%s/pagina.html", dir);
    size_t lp = 0;
    char *plantilla = interprete_leer_bytes(r, &lp);
    int ok = plantilla != NULL;
    if (ok) {
        snprintf(r, sizeof r, "%s%cjuego.paq", carpeta, SEP);
        ok = empaquetado_crear_datos(archivo, r, extras, num_extras) == 0;
        if (!ok) { free(plantilla); return 1; }
    }
    for (int i = 0; i < 3 && ok; i++) {
        snprintf(r, sizeof r, "%s/%s", i == 2 ? carpeta : dir, partes[i].nombre);
        partes[i].datos = (unsigned char *)interprete_leer_bytes(r, &partes[i].largo);
        ok = partes[i].datos != NULL;
        if (!ok || i == 2) continue;
        snprintf(r, sizeof r, "%s%c%s", carpeta, SEP, partes[i].nombre);
        FILE *f = fopen(r, "wb");
        ok = f && fwrite(partes[i].datos, 1, partes[i].largo, f) == partes[i].largo;
        if (f) ok = fclose(f) == 0 && ok;
        if (ok) printf("   + %s\n", partes[i].nombre);
    }
    if (ok && icono) {
        snprintf(r, sizeof r, "%s%cicono.png", carpeta, SEP);
        FILE *f = fopen(r, "wb");
        ok = f && fwrite(icono, 1, largo_icono, f) == largo_icono;
        if (f) ok = fclose(f) == 0 && ok;
        printf("   + icono.png\n");
    }
    char unico[1500], donde[1100], zip[1100];
    snprintf(donde, sizeof donde, "%s", carpeta);
    *(char *)base(donde) = '\0';
    snprintf(unico, sizeof unico, "%s%s.html", donde, fichero);
    snprintf(zip, sizeof zip, "%s.zip", carpeta);
    if (ok) {
        snprintf(r, sizeof r, "%s%cindex.html", carpeta, SEP);
        ok = escribir_pagina(r, plantilla, visible, id, icono, largo_icono, partes, 0) &&
             escribir_pagina(unico, plantilla, visible, id, icono, largo_icono, partes, 1);
        printf("   + index.html\n");
    } else fprintf(stderr, "\n❌ No se pudo preparar la carpeta '%s' (¿está entera la de %s?).\n\n", carpeta, dir);
    for (int i = 0; i < 3; i++) free(partes[i].datos);
    free(plantilla);
    if (!ok || zip_de(carpeta, zip, NULL, 0) != 0) return 1;
    if (empaquetado_usos() & USO_INTERNET)
        printf("\n⚠  El juego usa \"red\": en el navegador no se puede jugar con otros aparatos de la misma wifi.\n");
    printf("\n✅ Listo:\n");
    printf("   %s: se sube tal cual a itch.io (marca «This file will be played in the browser»), o la carpeta %s/ a tu web\n", zip, carpeta);
    printf("   %s: el juego entero en un archivo; se abre con doble clic y se puede enviar\n\n", unico);
    return 0;
}

int repartir_crear(const char *archivo, const RepartirOpciones *op, const char *const *extras, int num_extras) {
    int windows = op->para ? !strcmp(op->para, "windows") : !strcmp(PLATAFORMA, "windows");
    int de_otro = op->para && strcmp(op->para, PLATAFORMA) != 0;
    const char *plataforma = op->para ? op->para : PLATAFORMA;
    int escritorio = !strcmp(plataforma, "windows") || !strcmp(plataforma, "linux");
    char lince_otro[1300] = "";
    int web = !strcmp(plataforma, "web");
    if (de_otro && !web && !buscar_lince_para(op->para, lince_otro, sizeof lince_otro)) return 1;

    char archivo_base[512];
    snprintf(archivo_base, sizeof archivo_base, "%s", base(archivo));
    char *punto = strrchr(archivo_base, '.');
    if (punto) *punto = '\0';
    char visible[256], id[128], fichero[300];
    if (op->nombre) snprintf(visible, sizeof visible, "%s", op->nombre);
    else nombre_de_archivo(archivo, visible, sizeof visible);
    id_de_nombre(visible, id, sizeof id);
    if (op->nombre) nombre_archivo(visible, fichero, sizeof fichero);   /* el ejecutable se llama como el juego */
    else snprintf(fichero, sizeof fichero, "%s", archivo_base);

    char carpeta[1024];
    if (op->carpeta) snprintf(carpeta, sizeof carpeta, "%s", op->carpeta);
    else snprintf(carpeta, sizeof carpeta, "%s-%s", archivo_base, plataforma);
    size_t lc = strlen(carpeta);
    while (lc > 1 && (carpeta[lc - 1] == '/' || carpeta[lc - 1] == '\\')) carpeta[--lc] = '\0';

    /* el icono: --icono, o icono.png junto al juego */
    char ruta_icono[1200] = "";
    if (op->icono) snprintf(ruta_icono, sizeof ruta_icono, "%s", op->icono);
    else {
        char dir[1024];
        snprintf(dir, sizeof dir, "%s", archivo);
        char *b = (char *)base(dir);
        *b = '\0';
        snprintf(ruta_icono, sizeof ruta_icono, "%sicono.png", dir);
        struct stat sti;
        if (stat(ruta_icono, &sti) != 0) ruta_icono[0] = '\0';
    }
    unsigned char *icono = NULL, *icono_rgba = NULL;
    size_t largo_icono = 0;
    if (ruta_icono[0] && !(icono = icono_256(ruta_icono, &icono_rgba, &largo_icono))) return 1;

    struct stat st;
    if (stat(carpeta, &st) == 0 && !(st.st_mode & S_IFDIR)) {
        fprintf(stderr, "\n❌ '%s' ya existe y no es una carpeta.\n\n", carpeta);
        return 1;
    }
    CREAR_DIR(carpeta);
    if (stat(carpeta, &st) != 0) {
        fprintf(stderr, "\n❌ No se pudo crear la carpeta '%s'.\n\n", carpeta);
        return 1;
    }

    printf("\n🐆 Lince — Repartir\n\n");
    printf("   Juego   : %s («%s»)\n", archivo, visible);
    printf("   Para    : %s\n", windows ? "Windows" : web ? "la web" : plataforma);
    if (ruta_icono[0]) printf("   Icono   : %s\n", ruta_icono);
    printf("   Carpeta : %s\n\n", carpeta);

    if (web) {
        int r = repartir_web(archivo, carpeta, visible, id, fichero, icono, largo_icono, extras, num_extras);
        free(icono);
        free(icono_rgba);
        return r;
    }

    char itch[1600], zip[1100];
    snprintf(zip, sizeof zip, "%s.zip", carpeta);
    if (!strcmp(plataforma, "mac")) {
        int r = repartir_mac(archivo, carpeta, visible, id, fichero, lince_otro, icono, largo_icono, extras, num_extras, op->steam);
        free(icono);
        free(icono_rgba);
        snprintf(itch, sizeof itch, "[[actions]]\nname = \"play\"\npath = \"%s/%s.app\"\n", base(carpeta), fichero);
        if (r || repartir_zip_itch(carpeta, zip, itch) != 0) return 1;
        if (op->steam && !escribir_steam(archivo, carpeta, visible, id, op->steam)) return 1;
        printf("\n✅ Listo:\n   %s/ y %s: se descomprime y se juega, sin instalar nada (y el .zip se sube tal cual a itch.io)\n", carpeta, zip);
        printf("   La primera vez, macOS pide confirmar que se abra: el LEEME.txt dice cómo. Ese aviso solo se quita firmando\n"
               "   la app con una cuenta de desarrollador de Apple, que es de pago.\n\n");
        return 0;
    }

    /* 1. La carpeta: el juego, SDL2 y el LEEME (y el .zip, listo para itch.io) */
    char exe[1100];
    snprintf(exe, sizeof exe, windows ? "%s.exe" : "%s", fichero);
    char ruta_exe[2200];
    snprintf(ruta_exe, sizeof ruta_exe, "%s%c%s", carpeta, SEP, exe);
    char *meta = escritorio_paquete_texto("carpeta", visible, id);
    if (de_otro) empaquetado_poner_base(lince_otro);
    if (escritorio && meta) empaquetado_poner_dato("lince:paquete", meta, strlen(meta));
    if (icono) empaquetado_poner_dato("lince:icono.png", (const char *)icono, largo_icono);
    free(meta);
    if (empaquetado_crear(archivo, ruta_exe, extras, num_extras) != 0) return 1;
    if (windows) retocar_exe(ruta_exe, icono_rgba);
    printf("   + %s\n", exe);
    int hay_sdl = (de_otro ? copiar_sdl_de(lince_otro, carpeta, windows) : copiar_sdl(carpeta)) > 0;

    /* 2. Todo en un archivo: el instalador de Windows o el archivo único de Linux */
    char unico[1200] = "", ruta_unico[2400] = "";
    if (escritorio) {
        snprintf(unico, sizeof unico, windows ? "%s-instalar.exe" : "%s.x86_64", fichero);
        char dir[1100];
        snprintf(dir, sizeof dir, "%s", carpeta);
        char *b = (char *)base(dir);
        *b = '\0';
        snprintf(ruta_unico, sizeof ruta_unico, "%s%s", dir, unico);
        meta = escritorio_paquete_texto(windows ? "instalador" : "archivo", visible, id);
        if (de_otro) empaquetado_poner_base(lince_otro);
        if (meta) empaquetado_poner_dato("lince:paquete", meta, strlen(meta));
        free(meta);
        if (icono) empaquetado_poner_dato("lince:icono.png", (const char *)icono, largo_icono);
        meter_bibliotecas(carpeta, windows);
        printf("\n");
        if (empaquetado_crear(archivo, ruta_unico, extras, num_extras) != 0) return 1;
        if (windows) retocar_exe(ruta_unico, icono_rgba);
    }
    escribir_leeme(carpeta, exe, hay_sdl, windows, unico[0] ? unico : NULL);
    printf("   + LEEME.txt\n");
    if (!hay_sdl)
        printf("\n⚠  No se encontró SDL2 %s, así que no va dentro:\n"
               "   quien juegue necesitará instalarla.\n", de_otro ? "junto a ese Lince" : "en este equipo");

    if (op->steam && !copiar_steam(plataforma, carpeta)) return 1;
    snprintf(itch, sizeof itch, "[[actions]]\nname = \"play\"\npath = \"%s/%s\"\n", base(carpeta), exe);
    if (repartir_zip_itch(carpeta, zip, escritorio ? itch : NULL) != 0) return 1;
    free(icono);
    free(icono_rgba);
    if (op->steam && !escribir_steam(archivo, carpeta, visible, id, op->steam)) return 1;
    printf("\n✅ Listo:\n");
    printf("   %s/ y %s: se descomprime y se juega, sin instalar nada (y el .zip se sube tal cual a itch.io)\n", carpeta, zip);
    if (ruta_unico[0] && windows) printf("   %s: el instalador, todo en un archivo (menú Inicio y desinstalar como cualquier programa)\n", ruta_unico);
    else if (ruta_unico[0]) printf("   %s: todo en un archivo, también SDL2; la primera vez se ofrece a ponerse en el menú\n", ruta_unico);
    printf("\n");
    return 0;
}

/* ── ZIP sin comprimir ──
   Las imágenes PNG y los sonidos OGG ya van comprimidos, así que comprimir
   otra vez apenas ahorra. Los permisos de Unix van en los atributos externos
   para que el ejecutable siga siéndolo al descomprimir. */
static uint32_t crc32_de(const unsigned char *p, size_t n) {
    static uint32_t tabla[256];
    if (!tabla[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            tabla[i] = c;
        }
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = tabla[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void p16(FILE *f, unsigned v) { fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f); }
static void p32(FILE *f, uint32_t v) { p16(f, v & 0xFFFF); p16(f, v >> 16); }

typedef struct { char *nombre; uint32_t crc, tam, pos, modo; } EntradaZip;

static int comparar(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

int repartir_zip(const char *carpeta, const char *zip) { return repartir_zip_itch(carpeta, zip, NULL); }

int repartir_zip_itch(const char *carpeta, const char *zip, const char *itch) { return zip_de(carpeta, zip, itch, 1); }

/* Los archivos de una carpeta y de sus subcarpetas, sin los ocultos */
static void listar(const char *carpeta, const char *dentro, char **nombres, int *n, int max) {
    char ruta[2400], sub[1200];
    struct stat st;
#ifdef _WIN32
    snprintf(ruta, sizeof ruta, "%s\\%s*", carpeta, dentro);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(ruta, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const char *x = fd.cFileName;
#else
    snprintf(ruta, sizeof ruta, "%s/%s", carpeta, dentro);
    DIR *d = opendir(ruta);
    struct dirent *e;
    while (d && (e = readdir(d)) != NULL) {
        const char *x = e->d_name;
#endif
        if (x[0] == '.' || *n >= max) continue;
        snprintf(sub, sizeof sub, "%s%s", dentro, x);
        snprintf(ruta, sizeof ruta, "%s/%s", carpeta, sub);
        if (stat(ruta, &st) != 0) continue;
        if ((st.st_mode & S_IFMT) == S_IFDIR) { strcat(sub, "/"); listar(carpeta, sub, nombres, n, max); }
        else if ((st.st_mode & S_IFMT) == S_IFREG) nombres[(*n)++] = strdup(sub);
#ifdef _WIN32
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    }
    if (d) closedir(d);
#endif
}

/* con_raiz: los archivos, dentro de una carpeta; sin ella, sueltos (itch.io busca index.html en la raíz) */
static int zip_de(const char *carpeta, const char *zip, const char *itch, int con_raiz) {
    char *nombres[512];              /* con su ruta desde la carpeta (las .app de Mac tienen subcarpetas) */
    int n = 0;
    listar(carpeta, "", nombres, &n, 512);
    qsort(nombres, (size_t)n, sizeof(char *), comparar);

    FILE *f = fopen(zip, "wb");
    if (!f) { fprintf(stderr, "\n❌ No se pudo crear '%s'.\n\n", zip); return 1; }
    time_t ahora = time(NULL);
    struct tm *t = localtime(&ahora);
    unsigned hora = (unsigned)(t->tm_hour << 11 | t->tm_min << 5 | t->tm_sec / 2);
    unsigned fecha = (unsigned)((t->tm_year - 80) << 9 | (t->tm_mon + 1) << 5 | t->tm_mday);
    const char *raiz = base(carpeta);

    EntradaZip *ent = calloc((size_t)n + 2, sizeof(EntradaZip));
    int ne = 0, ok = 1;
    for (int i = itch ? -2 : con_raiz ? -1 : 0; i < n && ok; i++) {
        /* i = -2: el .itch.toml, en la raíz (donde lo busca itch.io); -1: la propia carpeta */
        char nombre[1200];
        char *datos = NULL;
        size_t largo = 0;
        uint32_t modo = 040755;
        if (i == -2) {
            snprintf(nombre, sizeof nombre, ".itch.toml");
            largo = strlen(itch);
            datos = malloc(largo + 1);
            if (!datos) { ok = 0; break; }
            memcpy(datos, itch, largo + 1);
            modo = 0100644;
        } else if (i < 0) snprintf(nombre, sizeof nombre, "%s/", raiz);
        else {
            snprintf(nombre, sizeof nombre, "%s%s%s", con_raiz ? raiz : "", con_raiz ? "/" : "", nombres[i]);
            char r[2048];
            snprintf(r, sizeof r, "%s%c%s", carpeta, SEP, nombres[i]);
            datos = interprete_leer_bytes(r, &largo);
            if (!datos || largo > 0xFFFFFFF0u) { free(datos); ok = 0; break; }
            modo = 0100644;
#ifndef _WIN32
            struct stat st;
            if (stat(r, &st) == 0 && (st.st_mode & 0111)) modo = 0100755;
#else
            size_t l = strlen(nombres[i]);
            if ((l > 4 && _stricmp(nombres[i] + l - 4, ".exe") == 0) || strstr(nombres[i], ".app/Contents/MacOS/")) modo = 0100755;
#endif
        }
        EntradaZip *z = &ent[ne++];
        z->nombre = strdup(nombre);
        z->crc = datos ? crc32_de((const unsigned char *)datos, largo) : 0;
        z->tam = (uint32_t)largo;
        z->pos = (uint32_t)ftell(f);
        z->modo = modo;
        p32(f, 0x04034b50); p16(f, 20); p16(f, 0x0800); p16(f, 0);      /* UTF-8, sin comprimir */
        p16(f, hora); p16(f, fecha);
        p32(f, z->crc); p32(f, z->tam); p32(f, z->tam);
        p16(f, (unsigned)strlen(nombre)); p16(f, 0);
        fwrite(nombre, 1, strlen(nombre), f);
        if (datos) fwrite(datos, 1, largo, f);
        free(datos);
    }
    uint32_t inicio = (uint32_t)ftell(f);
    for (int i = 0; i < ne; i++) {
        EntradaZip *z = &ent[i];
        p32(f, 0x02014b50); p16(f, 3 << 8 | 20); p16(f, 20); p16(f, 0x0800); p16(f, 0);
        p16(f, hora); p16(f, fecha);
        p32(f, z->crc); p32(f, z->tam); p32(f, z->tam);
        p16(f, (unsigned)strlen(z->nombre)); p16(f, 0); p16(f, 0); p16(f, 0); p16(f, 0);
        p32(f, z->modo << 16 | ((z->modo & 040000) ? 0x10 : 0));        /* + atributo de carpeta de MS-DOS */
        p32(f, z->pos);
        fwrite(z->nombre, 1, strlen(z->nombre), f);
    }
    uint32_t fin = (uint32_t)ftell(f);
    p32(f, 0x06054b50); p16(f, 0); p16(f, 0); p16(f, (unsigned)ne); p16(f, (unsigned)ne);
    p32(f, fin - inicio); p32(f, inicio); p16(f, 0);
    ok = ok && !ferror(f);
    ok = fclose(f) == 0 && ok;
    for (int i = 0; i < ne; i++) free(ent[i].nombre);
    free(ent);
    for (int i = 0; i < n; i++) free(nombres[i]);
    if (!ok) { fprintf(stderr, "\n❌ Error al escribir '%s'.\n\n", zip); return 1; }
    return 0;
}
