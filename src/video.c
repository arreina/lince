/*
 * 🐆 Lince — video.c
 * Envoltorio de pl_mpeg (src/terceros) para el módulo juego.
 */
#include "video.h"
#include <stdlib.h>
#include <string.h>

#define PL_MPEG_IMPLEMENTATION
#define PLM_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#include "terceros/pl_mpeg.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#define MAX_LADO 4096

struct Video { plm_t *plm; unsigned char *bytes; size_t largo; int ancho, alto; double siguiente, paso; int acabado; };

/* Los fotogramas que hay, contando sus cabeceras (00 00 01 00): la duración que
   da pl_mpeg es la de las marcas de tiempo, y se queda corta */
static int cuantos_fotogramas(unsigned char *bytes, size_t largo) {
    plm_demux_t *d = plm_demux_create(plm_buffer_create_with_memory(bytes, largo, FALSE), TRUE);
    int n = 0;
    unsigned ultimos = ~0u;
    plm_packet_t *p;
    while (d && plm_demux_has_headers(d) && (p = plm_demux_decode(d)) != NULL)
        if (p->type == PLM_DEMUX_PACKET_VIDEO_1)
            for (size_t i = 0; i < p->length; i++) {
                ultimos = ultimos << 8 | p->data[i];
                if (ultimos == 0x00000100u) n++;
            }
    if (d) plm_demux_destroy(d);
    return n;
}

Video *video_abrir(unsigned char *bytes, size_t largo, int *ancho, int *alto, double *duracion) {
    plm_t *p = largo > 16 ? plm_create_with_memory(bytes, largo, FALSE) : NULL;
    int w = p && plm_has_headers(p) ? plm_get_width(p) : 0, h = w ? plm_get_height(p) : 0;
    double fps = w ? plm_get_framerate(p) : 0;
    Video *v = w > 0 && h > 0 && w <= MAX_LADO && h <= MAX_LADO && fps > 1 && fps < 240 ? calloc(1, sizeof *v) : NULL;
    if (!v) { if (p) plm_destroy(p); free(bytes); return NULL; }
    plm_set_audio_enabled(p, FALSE);
    v->plm = p; v->bytes = bytes; v->largo = largo; v->ancho = w; v->alto = h; v->paso = 1 / fps;
    *ancho = w; *alto = h;
    *duracion = cuantos_fotogramas(bytes, largo) / fps;
    video_rebobinar(v);
    return v;
}

int video_hasta(Video *v, double t, unsigned char *rgba) {
    plm_frame_t *f = NULL;
    /* los atrasados se descomprimen sin dibujarse: cada uno sale del anterior */
    while (!v->acabado && v->siguiente <= t + 1e-6) {
        plm_frame_t *n = plm_decode_video(v->plm);
        if (!n) { v->acabado = 1; break; }
        f = n;
        v->siguiente += v->paso;
    }
    if (f) {
        for (size_t i = 3, n = (size_t)v->ancho * v->alto * 4; i < n; i += 4) rgba[i] = 255;
        plm_frame_to_rgba(f, rgba, v->ancho * 4);
        return 1;
    }
    return v->acabado && v->siguiente <= t ? -1 : 0;
}

void video_rebobinar(Video *v) {
    plm_rewind(v->plm);
    v->siguiente = 0;
    v->acabado = 0;
}

/* Con otro lector: así el del dibujo no guarda el sonido que va saltando */
short *video_sonido(Video *v, int *frecuencia, int *muestras) {
    plm_t *p = plm_create_with_memory(v->bytes, v->largo, FALSE);
    short *s = NULL;
    size_t n = 0, cabe = 0;
    if (p && plm_has_headers(p) && plm_get_num_audio_streams(p) > 0 && (*frecuencia = plm_get_samplerate(p)) > 0) {
        plm_set_video_enabled(p, FALSE);
        plm_samples_t *m;
        while ((m = plm_decode_audio(p)) != NULL) {
            if (n + m->count > cabe) {
                cabe = (n + m->count) * 2 + 65536;
                short *mas = cabe < 200000000 ? realloc(s, cabe * 2 * sizeof(short)) : NULL;     /* más de una hora: lo que haya */
                if (!mas) break;
                s = mas;
            }
            for (unsigned i = 0; i < m->count * 2; i++) {
                float x = m->interleaved[i];
                s[n * 2 + i] = (short)((x < -1 ? -1 : x > 1 ? 1 : x) * 32767);
            }
            n += m->count;
        }
    }
    if (p) plm_destroy(p);
    *muestras = (int)n;
    if (!n) { free(s); return NULL; }
    return s;
}

void video_cerrar(Video *v) {
    if (!v) return;
    plm_destroy(v->plm);
    free(v->bytes);
    free(v);
}
