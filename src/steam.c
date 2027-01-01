/*
 * 🐆 Lince — steam.c
 * Steam (ver steam.h). La biblioteca de Steamworks (steam_api64.dll,
 * libsteam_api.so o .dylib) no va con Lince: la descarga cada uno con su
 * cuenta de desarrollador y 'lince repartir --steam' la pone junto al juego.
 * Aquí se carga al usarla, por su interfaz en C (steam_api_flat.h), así que no
 * hace falta para compilar, y sin ella el juego funciona igual.
 *
 * Los nombres de las interfaces llevan su versión (SteamAPI_SteamUserStats_v013):
 * se prueba de la más nueva a la más antigua para que valga cualquier SDK.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "steam.h"
#include "empaquetado.h"
#include "interprete.h"

const char *steam_biblioteca(const char *sistema, const char **en_sdk) {
    int w = !strcmp(sistema, "windows"), m = !strcmp(sistema, "mac");
    if (en_sdk) *en_sdk = w ? "redistributable_bin/win64" : m ? "redistributable_bin/osx" : "redistributable_bin/linux64";
    return w ? "steam_api64.dll" : m ? "libsteam_api.dylib" : "libsteam_api.so";
}

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
int steam_orden(const char *orden, const char *a, const char *b, double n, double m, char *salida, size_t max) {
    (void)orden; (void)a; (void)b; (void)n; (void)m; (void)salida; (void)max;
    return 0;
}
void steam_vuelta(void) {}
#else

#ifdef _WIN32
#include <windows.h>
#define ABRIR(r)      ((void *)LoadLibraryA(r))
#define SIMBOLO(h, n) ((void *)GetProcAddress((HMODULE)(h), n))
#define SISTEMA "windows"
#pragma pack(push, 8)          /* como las estructuras de Steamworks en Windows... */
#else
#include <dlfcn.h>
#define ABRIR(r)      dlopen(r, RTLD_NOW)
#define SIMBOLO(h, n) dlsym(h, n)
#ifdef __APPLE__
#define SISTEMA "mac"
#else
#define SISTEMA "linux"
#endif
#pragma pack(push, 4)          /* ...y en Linux y Mac */
#endif
typedef struct { uint64_t marcador; uint8_t hay; } Encontrado;                                    /* 1104 */
typedef struct { uint64_t marcador, entradas; int32_t cuantas; } Descargado;                       /* 1105 */
typedef struct { uint8_t bien; uint64_t marcador; int32_t puntos; uint8_t cambio; int32_t puesto, antes; } Subido;   /* 1106 */
typedef struct { uint32_t id[2]; int32_t puesto, puntos, detalles; uint64_t archivo; } Entrada;
#pragma pack(pop)

static void *_lib, *_stats, *_utils, *_amigos, *_usuario, *_apps;
static int _probado;
static char _por[1024] = "no se ha intentado";

static struct {
    void (*Vuelta)(void);
    void (*Cerrar)(void);
    bool (*Lograr)(void *, const char *);
    bool (*Quitar)(void *, const char *);
    bool (*Logrado)(void *, const char *, bool *);
    uint32_t (*Cuantos)(void *);
    const char *(*NombreLogro)(void *, uint32_t);
    bool (*Progreso)(void *, const char *, uint32_t, uint32_t);
    bool (*PonerEntero)(void *, const char *, int32_t);
    bool (*PonerDecimal)(void *, const char *, float);
    bool (*LeerEntero)(void *, const char *, int32_t *);
    bool (*LeerDecimal)(void *, const char *, float *);
    bool (*Guardar)(void *);
    bool (*Pedir)(void *);                                        /* solo hasta el SDK 1.60 */
    uint64_t (*Buscar)(void *, const char *, int, int);
    uint64_t (*Subir)(void *, uint64_t, int, int32_t, const int32_t *, int);
    uint64_t (*Descargar)(void *, uint64_t, int, int, int);
    bool (*LeerEntrada)(void *, uint64_t, int, Entrada *, int32_t *, int);
    bool (*Acabada)(void *, uint64_t, bool *);
    bool (*Resultado)(void *, uint64_t, void *, int, int, bool *);
    uint32_t (*App)(void *);
    const char *(*Nombre)(void *);
    const char *(*NombreDe)(void *, uint64_t);
    void (*Capa)(void *, const char *);
    uint64_t (*Yo)(void *);
    const char *(*Idioma)(void *);
} S;

static void *interfaz(const char *cual) {
    for (int v = 40; v > 0; v--) {
        char n[80];
        snprintf(n, sizeof n, "SteamAPI_%s_v%03d", cual, v);
        void *(*f)(void) = (void *(*)(void))SIMBOLO(_lib, n);
        if (f) return f();
    }
    return NULL;
}

/* La biblioteca: LINCE_STEAM, junto al ejecutable o junto al programa */
static void *abrir_biblioteca(void) {
    const char *nombre = steam_biblioteca(SISTEMA, NULL), *e = getenv("LINCE_STEAM");
    char ruta[2200];
    void *h = NULL;
    if (e && *e) return ABRIR(e);
    if (empaquetado_ruta_ejecutable(ruta, sizeof ruta - 64)) {
        char *b = ruta;
        for (char *c = ruta; *c; c++) if (*c == '/' || *c == '\\') b = c + 1;
        strcpy(b, nombre);
        h = ABRIR(ruta);
#ifdef __APPLE__
        if (!h) { strcpy(b, "../Frameworks/libsteam_api.dylib"); h = ABRIR(ruta); }
#endif
    }
    if (!h && interprete_archivo_principal()) {
        snprintf(ruta, sizeof ruta - 64, "%s", interprete_archivo_principal());
        char *b = ruta;
        for (char *c = ruta; *c; c++) if (*c == '/' || *c == '\\') b = c + 1;
        if (b == ruta) snprintf(ruta, sizeof ruta, "./%s", nombre);
        else strcpy(b, nombre);
        h = ABRIR(ruta);
    }
    return h;
}

/* Mientras se hace el juego: el número de la app, de steam_appid.txt junto al programa */
static void numero_de_app(void) {
    if (getenv("SteamAppId") || !interprete_archivo_principal()) return;
    char ruta[2200], t[32] = "";
    snprintf(ruta, sizeof ruta - 32, "%s", interprete_archivo_principal());
    char *b = ruta;
    for (char *c = ruta; *c; c++) if (*c == '/' || *c == '\\') b = c + 1;
    strcpy(b, "steam_appid.txt");
    FILE *f = fopen(ruta, "rb");
    if (!f) return;
    size_t n = fread(t, 1, sizeof t - 1, f);
    fclose(f);
    t[n] = '\0';
    t[strspn(t, "0123456789")] = '\0';
    if (!*t) return;
#ifdef _WIN32
    char v[64];
    snprintf(v, sizeof v, "SteamAppId=%s", t); _putenv(v);
    snprintf(v, sizeof v, "SteamGameId=%s", t); _putenv(v);
    SetEnvironmentVariableA("SteamAppId", t);
    SetEnvironmentVariableA("SteamGameId", t);
#else
    setenv("SteamAppId", t, 1);
    setenv("SteamGameId", t, 1);
#endif
}

static void cerrar(void) { if (S.Cerrar) S.Cerrar(); S.Cerrar = NULL; }

static int listo(void) {
    if (_probado) return _stats != NULL;
    _probado = 1;
    _lib = abrir_biblioteca();
    if (!_lib) { snprintf(_por, sizeof _por, "no está la biblioteca de Steamworks (%s)", steam_biblioteca(SISTEMA, NULL)); return 0; }
    numero_de_app();
    int (*init_flat)(char *) = (int (*)(char *))SIMBOLO(_lib, "SteamAPI_InitFlat");
    bool (*init)(void) = (bool (*)(void))SIMBOLO(_lib, "SteamAPI_Init");
    char porque[1024] = "";
    int ok = init_flat ? init_flat(porque) == 0 : init ? init() : 0;
    porque[sizeof porque - 1] = '\0';
    if (!ok) { snprintf(_por, sizeof _por, "%s", porque[0] ? porque : "Steam no está abierto"); return 0; }
#define F(campo, nombre) *(void **)(&S.campo) = SIMBOLO(_lib, nombre)
    F(Vuelta, "SteamAPI_RunCallbacks");                           F(Cerrar, "SteamAPI_Shutdown");
    F(Lograr, "SteamAPI_ISteamUserStats_SetAchievement");         F(Quitar, "SteamAPI_ISteamUserStats_ClearAchievement");
    F(Logrado, "SteamAPI_ISteamUserStats_GetAchievement");        F(Cuantos, "SteamAPI_ISteamUserStats_GetNumAchievements");
    F(NombreLogro, "SteamAPI_ISteamUserStats_GetAchievementName"); F(Progreso, "SteamAPI_ISteamUserStats_IndicateAchievementProgress");
    F(PonerEntero, "SteamAPI_ISteamUserStats_SetStatInt32");      F(PonerDecimal, "SteamAPI_ISteamUserStats_SetStatFloat");
    F(LeerEntero, "SteamAPI_ISteamUserStats_GetStatInt32");       F(LeerDecimal, "SteamAPI_ISteamUserStats_GetStatFloat");
    F(Guardar, "SteamAPI_ISteamUserStats_StoreStats");            F(Pedir, "SteamAPI_ISteamUserStats_RequestCurrentStats");
    F(Buscar, "SteamAPI_ISteamUserStats_FindOrCreateLeaderboard"); F(Subir, "SteamAPI_ISteamUserStats_UploadLeaderboardScore");
    F(Descargar, "SteamAPI_ISteamUserStats_DownloadLeaderboardEntries");
    F(LeerEntrada, "SteamAPI_ISteamUserStats_GetDownloadedLeaderboardEntry");
    F(Acabada, "SteamAPI_ISteamUtils_IsAPICallCompleted");        F(Resultado, "SteamAPI_ISteamUtils_GetAPICallResult");
    F(App, "SteamAPI_ISteamUtils_GetAppID");                      F(Nombre, "SteamAPI_ISteamFriends_GetPersonaName");
    F(NombreDe, "SteamAPI_ISteamFriends_GetFriendPersonaName");   F(Capa, "SteamAPI_ISteamFriends_ActivateGameOverlay");
    F(Yo, "SteamAPI_ISteamUser_GetSteamID");                      F(Idioma, "SteamAPI_ISteamApps_GetCurrentGameLanguage");
#undef F
    _utils = interfaz("SteamUtils");
    _amigos = interfaz("SteamFriends");
    _usuario = interfaz("SteamUser");
    _apps = interfaz("SteamApps");
    void *stats = interfaz("SteamUserStats");
    if (!stats || !_utils || !_amigos || !_usuario || !S.Vuelta || !S.Lograr || !S.Logrado || !S.Guardar || !S.Acabada || !S.Resultado ||
        !S.Buscar || !S.Subir || !S.Descargar || !S.LeerEntrada || !S.Nombre || !S.NombreDe || !S.Yo) {
        snprintf(_por, sizeof _por, "esta versión de la biblioteca de Steamworks no se entiende con Lince");
        cerrar();
        return 0;
    }
    _stats = stats;
    atexit(cerrar);
    if (S.Pedir) S.Pedir(_stats);
    S.Vuelta();
    _por[0] = '\0';
    return 1;
}

/* ── Marcadores: una cola, porque cada paso tarda lo que tarde Internet ──
   buscar el marcador → subir los puntos o pedir los mejores */
typedef struct { char nombre[128]; uint64_t id; int fallo, menor; } Marcador;
typedef struct { int marcador, que, puntos, de, cuantos, paso; uint64_t llamada; } Encargo;    /* que: 1 subir, 2 pedir */
static Marcador _marcadores[32];
static int _nmarcadores;
static Encargo _encargos[32];
static int _nencargos;
static char *_mejores;                       /* la última lista, en JSON (o "error") */
static char _subido[200];

static int marcador_de(const char *nombre, int menor) {
    for (int i = 0; i < _nmarcadores; i++) if (!strcmp(_marcadores[i].nombre, nombre)) return i;
    if (_nmarcadores == 32) return -1;
    Marcador *m = &_marcadores[_nmarcadores];
    memset(m, 0, sizeof *m);
    snprintf(m->nombre, sizeof m->nombre, "%s", nombre);
    m->menor = menor;
    return _nmarcadores++;
}

static void en_json(char **t, size_t *n, size_t *cap, const char *s, int escapar) {
    for (; *s; s++) {
        if (*n + 8 > *cap) *t = realloc(*t, *cap = *cap ? *cap * 2 : 1024);
        unsigned char c = (unsigned char)*s;
        if (escapar && (c == '"' || c == '\\')) { (*t)[(*n)++] = '\\'; (*t)[(*n)++] = (char)c; }
        else if (escapar && c < 32) *n += (size_t)sprintf(*t + *n, "\\u%04x", c);
        else (*t)[(*n)++] = (char)c;
    }
    (*t)[*n] = '\0';
}

static void acabar(Encargo *e, int bien) {
    if (!bien && e->que == 2) { free(_mejores); _mejores = strdup("error"); }
    if (!bien && e->que == 1) snprintf(_subido, sizeof _subido, "error");
    int i = (int)(e - _encargos);
    memmove(e, e + 1, sizeof *e * (size_t)(_nencargos - i - 1));
    _nencargos--;
}

static void avanzar_encargo(void) {
    if (!_nencargos) return;
    Encargo *e = &_encargos[0];
    Marcador *m = &_marcadores[e->marcador];
    bool fallo = false;
    if (e->llamada && !S.Acabada(_utils, e->llamada, &fallo)) return;      /* aún viaja */
    if (e->paso == 0) {
        if (m->id) { e->paso = 2; return; }
        e->llamada = S.Buscar(_stats, m->nombre, m->menor ? 1 : 2, 1);
        e->paso = 1;
        if (!e->llamada) acabar(e, 0);
    } else if (e->paso == 1) {
        Encontrado r = {0, 0};
        if (fallo || !S.Resultado(_utils, e->llamada, &r, (int)sizeof r, 1104, &fallo) || fallo || !r.hay) { acabar(e, 0); return; }
        m->id = r.marcador;
        e->llamada = 0;
        e->paso = 2;
    } else if (e->paso == 2) {
        int c = e->cuantos;
        e->llamada = e->que == 1 ? S.Subir(_stats, m->id, 1, e->puntos, NULL, 0)
                                 : S.Descargar(_stats, m->id, e->de, e->de == 1 ? -(c / 2) : 1, e->de == 1 ? c - c / 2 - 1 : c);
        e->paso = 3;
        if (!e->llamada) acabar(e, 0);
    } else if (e->que == 1) {
        Subido r;
        memset(&r, 0, sizeof r);
        if (fallo || !S.Resultado(_utils, e->llamada, &r, (int)sizeof r, 1106, &fallo) || fallo || !r.bien) { acabar(e, 0); return; }
        snprintf(_subido, sizeof _subido, "{\"puntos\": %d, \"mejora\": %s, \"puesto\": %d}", (int)r.puntos, r.cambio ? "true" : "false", (int)r.puesto);
        acabar(e, 1);
    } else {
        Descargado r;
        memset(&r, 0, sizeof r);
        if (fallo || !S.Resultado(_utils, e->llamada, &r, (int)sizeof r, 1105, &fallo) || fallo) { acabar(e, 0); return; }
        char *t = NULL, b[96];
        size_t n = 0, cap = 0;
        uint64_t yo = S.Yo(_usuario);
        en_json(&t, &n, &cap, "[", 0);
        int van = 0;
        for (int i = 0; i < r.cuantas; i++) {
            Entrada x;
            memset(&x, 0, sizeof x);
            if (!S.LeerEntrada(_stats, r.entradas, i, &x, NULL, 0)) continue;
            uint64_t id = (uint64_t)x.id[0] | (uint64_t)x.id[1] << 32;
            const char *nombre = S.NombreDe(_amigos, id);
            snprintf(b, sizeof b, "%s{\"puesto\": %d, \"puntos\": %d, \"yo\": %s, \"nombre\": \"", van++ ? ", " : "", (int)x.puesto, (int)x.puntos, id == yo ? "true" : "false");
            en_json(&t, &n, &cap, b, 0);
            en_json(&t, &n, &cap, nombre ? nombre : "", 1);
            en_json(&t, &n, &cap, "\"}", 0);
        }
        en_json(&t, &n, &cap, "]", 0);
        free(_mejores);
        _mejores = t;
        acabar(e, 1);
    }
}

static int _por_guardar;
void steam_vuelta(void) {
    if (!_stats) return;
    if (_por_guardar) { _por_guardar = 0; S.Guardar(_stats); }    /* lo de este fotograma, de una vez */
    S.Vuelta();
    avanzar_encargo();
}

int steam_orden(const char *orden, const char *a, const char *b, double n, double m, char *salida, size_t max) {
    salida[0] = '\0';
    if (!strcmp(orden, "porque")) { snprintf(salida, max, "%s", listo() ? "" : _por); return 1; }
    if (!listo()) return 0;
    steam_vuelta();
    bool si = false;
    if (!strcmp(orden, "lista")) return 1;
    if (!strcmp(orden, "nombre")) { const char *t = S.Nombre(_amigos); snprintf(salida, max, "%s", t ? t : ""); return 1; }
    if (!strcmp(orden, "idioma")) { const char *t = _apps && S.Idioma ? S.Idioma(_apps) : NULL; snprintf(salida, max, "%s", t ? t : ""); return 1; }
    if (!strcmp(orden, "app")) { snprintf(salida, max, "%u", S.App ? (unsigned)S.App(_utils) : 0); return 1; }
    if (!strcmp(orden, "logrado")) { if (!S.Logrado(_stats, a, &si)) return 0; snprintf(salida, max, "%s", si ? "si" : "no"); return 1; }
    if (!strcmp(orden, "lograr")) { if (!S.Lograr(_stats, a)) return 0; S.Guardar(_stats); return 1; }
    if (!strcmp(orden, "quitar")) { if (!S.Quitar || !S.Quitar(_stats, a)) return 0; _por_guardar = 1; return 1; }
    if (!strcmp(orden, "progreso")) return S.Progreso && S.Progreso(_stats, a, (uint32_t)n, (uint32_t)m);
    if (!strcmp(orden, "logros")) {
        size_t k = 0;
        for (uint32_t i = 0, c = S.Cuantos && S.NombreLogro ? S.Cuantos(_stats) : 0; i < c; i++) {
            const char *t = S.NombreLogro(_stats, i);
            if (t && k + strlen(t) + 2 < max) k += (size_t)snprintf(salida + k, max - k, "%s%s", k ? "\n" : "", t);
        }
        return 1;
    }
    if (!strcmp(orden, "poner")) {
        int ok = n == (double)(int32_t)n && S.PonerEntero(_stats, a, (int32_t)n);
        if (!ok) ok = S.PonerDecimal(_stats, a, (float)n);          /* en Steamworks está como decimal */
        if (ok) _por_guardar = 1;
        return ok;
    }
    if (!strcmp(orden, "leer")) {
        int32_t i = 0;
        float f = 0;
        if (S.LeerEntero(_stats, a, &i)) { snprintf(salida, max, "%d", (int)i); return 1; }
        if (S.LeerDecimal(_stats, a, &f)) { snprintf(salida, max, "%.7g", (double)f); return 1; }
        return 0;
    }
    if (!strcmp(orden, "subir") || !strcmp(orden, "pedir")) {
        int k = marcador_de(a, !strcmp(b, "menor") || strstr(b, ",menor") != NULL);
        if (k < 0 || _nencargos == 32) return 0;
        Encargo *e = &_encargos[_nencargos++];
        memset(e, 0, sizeof *e);
        e->marcador = k;
        e->que = orden[0] == 's' ? 1 : 2;
        e->puntos = (int)n;
        e->cuantos = (int)n;
        e->de = !strncmp(b, "cerca", 5) ? 1 : !strncmp(b, "amigos", 6) ? 2 : 0;
        if (e->que == 1) _subido[0] = '\0';
        else { free(_mejores); _mejores = NULL; }
        avanzar_encargo();
        return 1;
    }
    if (!strcmp(orden, "subido")) { snprintf(salida, max, "%s", _subido); return _subido[0] != '\0'; }
    if (!strcmp(orden, "mejores")) { if (!_mejores) return 0; snprintf(salida, max, "%s", _mejores); return 1; }
    if (!strcmp(orden, "capa")) { if (!S.Capa) return 0; S.Capa(_amigos, a); return 1; }
    return 0;
}
#endif
