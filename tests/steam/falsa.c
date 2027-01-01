/* Una Steamworks de mentira para las pruebas: las mismas funciones que la de
   verdad (steam_api_flat.h), con las respuestas de Internet unos fotogramas
   después. Apunta lo que se le pide en falsa.txt. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#ifdef _WIN32
#define X __declspec(dllexport)
#pragma pack(push, 8)
#else
#define X __attribute__((visibility("default")))
#pragma pack(push, 4)
#endif
typedef struct { uint64_t m; uint8_t hay; } Encontrado;
typedef struct { uint64_t m, e; int32_t n; } Descargado;
typedef struct { uint8_t bien; uint64_t m; int32_t puntos; uint8_t cambio; int32_t puesto, antes; } Subido;
typedef struct { uint32_t id[2]; int32_t puesto, puntos, detalles; uint64_t archivo; } Entrada;
#pragma pack(pop)
static int vueltas, mejor = 900, desde, hasta;
static int cuando[64], ultima;
static bool tiene[2];
static const char *const LOGROS[] = {"PRIMERO", "SEGUNDO"};
static void apunta(const char *f, ...) {
    FILE *s = fopen("falsa.txt", "a");
    va_list v;
    va_start(v, f);
    vfprintf(s, f, v);
    va_end(v);
    fputc('\n', s);
    fclose(s);
}
static uint64_t pide(void) { cuando[++ultima & 63] = vueltas + 4; return (uint64_t)ultima | (uint64_t)7 << 40; }
static int logro(const char *n) { for (int i = 0; i < 2; i++) if (!strcmp(n, LOGROS[i])) return i; return -1; }
X int  SteamAPI_InitFlat(char *e) {
    if (getenv("FALSA_CERRADO")) { strcpy(e, "Cannot create IPC pipe to Steam client process.  Steam is probably not running."); return 2; }
    apunta("abre %s", getenv("SteamAppId") ? getenv("SteamAppId") : "-");
    return 0;
}
X void SteamAPI_Shutdown(void) { apunta("cierra"); }
X void SteamAPI_RunCallbacks(void) { vueltas++; }
X void *SteamAPI_SteamUserStats_v013(void) { return (void *)1; }
X void *SteamAPI_SteamUtils_v010(void) { return (void *)2; }
X void *SteamAPI_SteamFriends_v018(void) { return (void *)3; }
X void *SteamAPI_SteamUser_v023(void) { return (void *)4; }
X void *SteamAPI_SteamApps_v008(void) { return (void *)5; }
X bool SteamAPI_ISteamUserStats_SetAchievement(void *s, const char *n) { int i = logro(n); apunta("logro %s %s", n, i < 0 ? "no existe" : "si"); if (i < 0 || s != (void *)1) return false; tiene[i] = true; return true; }
X bool SteamAPI_ISteamUserStats_ClearAchievement(void *s, const char *n) { (void)s; int i = logro(n); if (i >= 0) tiene[i] = false; return i >= 0; }
X bool SteamAPI_ISteamUserStats_GetAchievement(void *s, const char *n, bool *r) { (void)s; int i = logro(n); if (i >= 0) *r = tiene[i]; return i >= 0; }
X uint32_t SteamAPI_ISteamUserStats_GetNumAchievements(void *s) { (void)s; return 2; }
X const char *SteamAPI_ISteamUserStats_GetAchievementName(void *s, uint32_t i) { (void)s; return LOGROS[i]; }
X bool SteamAPI_ISteamUserStats_IndicateAchievementProgress(void *s, const char *n, uint32_t a, uint32_t b) { (void)s; apunta("progreso %s %u/%u", n, a, b); return true; }
static int32_t entero; static float decimal;
X bool SteamAPI_ISteamUserStats_SetStatInt32(void *s, const char *n, int32_t v) { (void)s; if (strcmp(n, "saltos")) return false; entero = v; return true; }
X bool SteamAPI_ISteamUserStats_SetStatFloat(void *s, const char *n, float v) { (void)s; if (strcmp(n, "metros")) return false; decimal = v; return true; }
X bool SteamAPI_ISteamUserStats_GetStatInt32(void *s, const char *n, int32_t *v) { (void)s; *v = entero; return !strcmp(n, "saltos"); }
X bool SteamAPI_ISteamUserStats_GetStatFloat(void *s, const char *n, float *v) { (void)s; *v = decimal; return !strcmp(n, "metros"); }
X bool SteamAPI_ISteamUserStats_StoreStats(void *s) { (void)s; apunta("guarda"); return true; }
X uint64_t SteamAPI_ISteamUserStats_FindOrCreateLeaderboard(void *s, const char *n, int orden, int tipo) { (void)s; apunta("marcador %s %d %d", n, orden, tipo); return pide(); }
X uint64_t SteamAPI_ISteamUserStats_UploadLeaderboardScore(void *s, uint64_t m, int como, int32_t p, const int32_t *d, int c) { (void)s; (void)d; (void)c; apunta("sube %d a %llx (%d)", p, (unsigned long long)m, como); return pide() | (uint64_t)(uint32_t)(p > mejor) << 32; }
X uint64_t SteamAPI_ISteamUserStats_DownloadLeaderboardEntries(void *s, uint64_t m, int de, int a, int b) { (void)s; (void)m; apunta("pide %d %d..%d", de, a, b); desde = a; hasta = b; return pide(); }
X bool SteamAPI_ISteamUserStats_GetDownloadedLeaderboardEntry(void *s, uint64_t e, int i, Entrada *x, int32_t *d, int c) {
    (void)s; (void)d; (void)c;
    if (e != 0xABCDEF0123ull) return false;
    x->id[0] = (uint32_t)(100 + i); x->id[1] = 0x01100001; x->puesto = i + 1; x->puntos = 1000 - i * 100;
    return true;
}
X bool SteamAPI_ISteamUtils_IsAPICallCompleted(void *u, uint64_t c, bool *f) { *f = false; return u == (void *)2 && vueltas >= cuando[c & 63]; }
X bool SteamAPI_ISteamUtils_GetAPICallResult(void *u, uint64_t c, void *r, int n, int cual, bool *f) {
    (void)u; *f = false;
    if (cual == 1104 && n == (int)sizeof(Encontrado)) { *(Encontrado *)r = (Encontrado){0x1122334455667788ull, 1}; return true; }
    if (cual == 1105 && n == (int)sizeof(Descargado)) { *(Descargado *)r = (Descargado){1, 0xABCDEF0123ull, 3}; return true; }
    if (cual == 1106 && n == (int)sizeof(Subido)) { *(Subido *)r = (Subido){1, 1, 1200, (uint8_t)(c >> 32 & 1), 4, 9}; return true; }
    apunta("resultado raro: %d de %d bytes", cual, n);
    return false;
}
X uint32_t SteamAPI_ISteamUtils_GetAppID(void *u) { (void)u; return 480; }
X const char *SteamAPI_ISteamFriends_GetPersonaName(void *a) { (void)a; return "Ñoño \"el rápido\""; }
X const char *SteamAPI_ISteamFriends_GetFriendPersonaName(void *a, uint64_t id) { (void)a; return (uint32_t)id == 101 ? "Ñoño \"el rápido\"" : "Ana"; }
X void SteamAPI_ISteamFriends_ActivateGameOverlay(void *a, const char *q) { (void)a; apunta("abre %s", q); }
X uint64_t SteamAPI_ISteamUser_GetSteamID(void *u) { (void)u; return 0x0110000100000065ull; }
X const char *SteamAPI_ISteamApps_GetCurrentGameLanguage(void *a) { (void)a; return "spanish"; }
