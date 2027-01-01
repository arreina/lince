/*
 * 🐆 Lince — web.c
 * Un juego en el navegador. Lince va compilado a WebAssembly con SDL2 dentro
 * (web/construir.sh) y el juego empaquetado (lince compilar --datos) lo deja la
 * página en /juego.paq antes de arrancar. Ver web/LEEME.md.
 *
 * El navegador no deja que un programa se quede con el hilo: presentar() le
 * devuelve el turno hasta el siguiente fotograma (Asyncify guarda la pila y la
 * repone), así que un juego se escribe igual que para el ordenador.
 */
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/stack.h>
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "web.h"
#include "empaquetado.h"
#include "interprete.h"

/* ── Esperar al siguiente fotograma ── */
EM_ASYNC_JS(void, js_fotograma, (), {
    await new Promise(r => requestAnimationFrame(r));
});

/* En una pantalla de 120 o 144 Hz se dejan pasar fotogramas hasta 1/60 s */
void web_fotograma(double desde) {
    do js_fotograma();
    while (emscripten_get_now() - desde * 1000 < 1000.0 / 60 - 3);
    web_ajustar();
}

/* ── El tamaño: el juego se dibuja con los píxeles que de verdad ocupa ── */
EM_JS(int, js_tamano, (int w, int h), { return Module.linceTamano ? Module.linceTamano(w, h) : 0; });

static SDL_Window *_ventana;
static int _w, _h;

static void esperar(Uint32 ms) { emscripten_sleep(ms); }

/* sin vsync de SDL (el ritmo lo pone web_fotograma) y sin que ceda el turno por su cuenta */
static SDL_Renderer *crear_dibujo(SDL_Window *v, int i, Uint32 banderas) {
    SDL_SetHint("SDL_EMSCRIPTEN_ASYNCIFY", "0");
    return SDL_CreateRenderer(v, i, banderas & ~(Uint32)SDL_RENDERER_PRESENTVSYNC);
}

static SDL_Window *crear_ventana(const char *titulo, int x, int y, int w, int h, Uint32 banderas) {
    _w = w; _h = h;
    _ventana = SDL_CreateWindow(titulo, x, y, w, h, banderas);
    return _ventana;
}

void web_ajustar(void) {
    if (!_ventana) return;
    int t = js_tamano(_w, _h), w = t >> 16, h = t & 0xFFFF, aw, ah;
    if (w < 1 || h < 1) return;
    SDL_GetWindowSize(_ventana, &aw, &ah);
    if (aw != w || ah != h) SDL_SetWindowSize(_ventana, w, h);
}

static void tamano_ventana(SDL_Window *v, int w, int h) { (void)v; _w = w; _h = h; web_ajustar(); }

/* La pantalla completa la da la página (el navegador la pide con un clic o una tecla) */
EM_JS(void, js_completa, (int si), { if (Module.linceCompleta) Module.linceCompleta(!!si); });
static int completa(SDL_Window *v, Uint32 banderas) { (void)v; js_completa(banderas != 0); return 0; }

EM_JS(void, js_titulo, (const char *t), { document.title = UTF8ToString(t); });
static void titulo(SDL_Window *v, const char *t) { (void)v; js_titulo(t); }

EM_JS(int, js_tactil, (), { return matchMedia("(pointer: coarse)").matches || navigator.maxTouchPoints > 0 ? 1 : 0; });
int web_tactil(void) { return js_tactil(); }

/* ── El teclado del móvil: un <input> escondido de la página ── */
EM_JS(void, js_teclado, (int si), { if (Module.linceTeclado) Module.linceTeclado(!!si); });
void web_teclado(int si) { js_teclado(si); }

EMSCRIPTEN_KEEPALIVE void web_escribir(const char *t) {
    while (*t) {                                       /* un evento por letra: caben 31 bytes */
        SDL_Event e;
        memset(&e, 0, sizeof e);
        e.type = SDL_TEXTINPUT;
        int k = 1;
        while ((t[k] & 0xC0) == 0x80 && k < 8) k++;
        memcpy(e.text.text, t, (size_t)k);
        t += k;
        SDL_PushEvent(&e);
    }
}
EMSCRIPTEN_KEEPALIVE void web_tecla(int codigo, int abajo) {
    SDL_Event e;
    memset(&e, 0, sizeof e);
    e.type = abajo ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.keysym.scancode = (SDL_Scancode)codigo;
    SDL_PushEvent(&e);
    if (abajo) web_pulsadas[codigo & 511] = 2;
}
unsigned char web_pulsadas[512];

/* ── Abrir una página, vibrar y la conexión ── */
EM_JS(void, js_vibrar, (int ms), { try { if (navigator.vibrate) navigator.vibrate(ms); } catch (e) {} });
void web_vibrar(int ms) { js_vibrar(ms); }
EM_JS(int, js_conexion, (), { return navigator.onLine === false ? 0 : 1; });
int web_conexion(void) { return js_conexion(); }

/* Las partidas: una carpeta que vive en el navegador (IndexedDB), una por juego
   porque en itch.io muchos juegos comparten dirección */
const char *web_partidas(void) { const char *p = getenv("LINCE_PARTIDAS"); return p && *p ? p : "/partidas"; }
EM_JS(void, js_guardar, (), { if (Module.linceGuardar) Module.linceGuardar(); });
void web_guardar(void) { js_guardar(); }

/* ── Las funciones de SDL que usa juego.h, por su nombre ── */
void *web_sdl(const char *nombre) {
#define S(f) {#f, (void *)f}
    static const struct { const char *nombre; void *fn; } T[] = {
        {"SDL_CreateWindow", (void *)crear_ventana}, {"SDL_SetWindowSize", (void *)tamano_ventana},
        {"SDL_SetWindowFullscreen", (void *)completa}, {"SDL_SetWindowTitle", (void *)titulo},
        S(SDL_Init), S(SDL_Quit), S(SDL_GetError), S(SDL_DestroyWindow), {"SDL_CreateRenderer", (void *)crear_dibujo}, S(SDL_DestroyRenderer),
        S(SDL_SetRenderDrawColor), S(SDL_SetRenderDrawBlendMode), S(SDL_RenderClear), S(SDL_RenderFillRect),
        S(SDL_RenderDrawRect), S(SDL_RenderDrawLine), S(SDL_RenderPresent), S(SDL_RenderReadPixels),
        S(SDL_CreateRGBSurfaceFrom), S(SDL_FreeSurface), S(SDL_RWFromFile), S(SDL_SaveBMP_RW), S(SDL_PollEvent),
        S(SDL_GetKeyboardState), S(SDL_GetMouseState), S(SDL_GetScancodeFromName), S(SDL_GetScancodeName), {"SDL_Delay", (void *)esperar},
        S(SDL_OpenAudioDevice), S(SDL_CloseAudioDevice), S(SDL_PauseAudioDevice), S(SDL_LockAudioDevice),
        S(SDL_UnlockAudioDevice), S(SDL_CreateTextureFromSurface), S(SDL_QueryTexture), S(SDL_DestroyTexture),
        S(SDL_RenderCopyEx), S(SDL_SetTextureAlphaMod), S(SDL_SetTextureColorMod), S(SDL_SetTextureBlendMode),
        S(SDL_RWFromConstMem), S(SDL_LoadBMP_RW), S(SDL_LoadWAV_RW), S(SDL_FreeWAV), S(SDL_NewAudioStream),
        S(SDL_AudioStreamPut), S(SDL_AudioStreamFlush), S(SDL_AudioStreamAvailable), S(SDL_AudioStreamGet),
        S(SDL_FreeAudioStream), S(SDL_NumJoysticks), S(SDL_IsGameController), S(SDL_GameControllerOpen),
        S(SDL_GameControllerClose), S(SDL_GameControllerGetButton), S(SDL_GameControllerGetAxis),
        S(SDL_RenderSetLogicalSize), S(SDL_GetRendererOutputSize), S(SDL_RenderWindowToLogical),
        S(SDL_GameControllerGetAttached), S(SDL_GameControllerGetJoystick), S(SDL_JoystickInstanceID),
        S(SDL_JoystickGetDeviceInstanceID), S(SDL_CreateTexture), S(SDL_UpdateTexture), S(SDL_SetRenderTarget),
        S(SDL_RenderSetClipRect), S(SDL_GetPreferredLocales), S(SDL_RenderGeometry), S(SDL_SetTextureScaleMode),
        S(SDL_free), S(SDL_ShowCursor), S(SDL_SetRelativeMouseMode), S(SDL_StartTextInput), S(SDL_StopTextInput),
        S(SDL_GetNumTouchDevices), S(SDL_GetTouchDevice), S(SDL_GetNumTouchFingers), S(SDL_GetTouchFinger),
        S(SDL_GetWindowSize), S(SDL_SetHint), S(SDL_GameControllerRumble), S(SDL_GetDisplayOrientation),
        S(SDL_RenderSetIntegerScale),
    };
#undef S
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) if (!strcmp(T[i].nombre, nombre)) return T[i].fn;
    return NULL;
}

/* La pila de verdad la lleva el navegador y no se puede medir, pero crece a la
   par que la de Emscripten: con unos 390 KB de esta se acaba la otra */
int web_pila_llena(void) { return emscripten_stack_get_base() - emscripten_stack_get_current() > 300 * 1024; }

void web_acabar(int codigo) { emscripten_force_exit(codigo); }

/* ── Arrancar ── */
int web_preparar(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    size_t largo = 0;
    FILE *f = fopen("/juego.paq", "rb");
    if (!f) { fprintf(stderr, "La página no trae el juego (juego.paq)\n"); return 0; }
    fseek(f, 0, SEEK_END);
    largo = (size_t)ftell(f);
    rewind(f);
    unsigned char *d = malloc(largo + 1);
    int ok = d && fread(d, 1, largo, f) == largo && empaquetado_cargar_datos(d, largo);
    fclose(f);
    free(d);
    remove("/juego.paq");                             /* ya está en memoria */
    if (!ok) { fprintf(stderr, "juego.paq no es un juego de Lince\n"); return 0; }
    /* los archivos que escriba el juego, donde el navegador los guarda */
    if (chdir(web_partidas()) != 0) fprintf(stderr, "no se pueden guardar partidas\n");
    return 1;
}
#else
typedef int lince_web_vacio;            /* en otros sistemas no hay nada aquí */
#endif
