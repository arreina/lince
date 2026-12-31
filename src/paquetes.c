/*
 * 🐆 Lince — paquetes.c
 * Gestor de paquetes: instalar, desinstalar, listar
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "paquetes.h"
#include "plataforma.h"
#ifdef LINCE_WINDOWS
#include <process.h>
#else
#include <sys/wait.h>
#endif
#include "firmar.h"
#include "permisos.h"
#include "lsp.h"

char *interprete_leer_fuente(const char *ruta);
const char *interprete_archivo_principal(void);   /* interprete.h (sin mezclarlo con windows.h) */

/* ─────────────────────────────────────────
   RUTAS
───────────────────────────────────────── */
#define ARCHIVO_PROYECTO "lince.paquetes"

static void dir_paquetes(char *buf, size_t max) {
#ifdef LINCE_WINDOWS
    const char *home = getenv("USERPROFILE");
    if (!home) home = "C:\\";
    snprintf(buf, max, "%s\\.lince\\paquetes", home);
#else
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    snprintf(buf, max, "%s/.lince/paquetes", home);
#endif
}

static void crear_dir_si_no_existe(const char *ruta) {
#ifdef LINCE_WINDOWS
    _mkdir(ruta);
#else
    /* Crear recursivamente */
    char tmp[1024];
    strncpy(tmp, ruta, sizeof(tmp) - 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
#endif
}

/* ─────────────────────────────────────────
   EXTRAER NOMBRE DE PAQUETE DESDE URL
───────────────────────────────────────── */
static void nombre_desde_url(const char *url, char *nombre, size_t max) {
    /* Tomar el último segmento de la URL sin extensión */
    const char *ultimo = strrchr(url, '/');
    if (ultimo) ultimo++; else ultimo = url;

    strncpy(nombre, ultimo, max - 1);
    nombre[max - 1] = '\0';

    /* Quitar .lince si tiene */
    char *ext = strstr(nombre, ".lince");
    if (ext) *ext = '\0';

    /* Quitar .git si tiene */
    char *git = strstr(nombre, ".git");
    if (git) *git = '\0';
}

/* ─────────────────────────────────────────
   PAQUETES DEL JUEGO, CON SU VERSIÓN
   'lince instalar <url>@v1.2' lo baja a paquetes/<nombre>.lince y lo apunta
   en lince.paquetes con la versión y su huella (SHA-256). 'lince instalar'
   sin nada baja otra vez exactamente eso: si lo que llega no tiene la misma
   huella, no lo cambia y lo dice. Así el juego funciona igual en cualquier
   ordenador y aunque el autor del paquete lo cambie.
───────────────────────────────────────── */
typedef struct { char nombre[128], version[128], origen[1024], huella[65], permisos[80]; } Entrada;

static int leer_proyecto(Entrada **out) {
    FILE *f = fopen(ARCHIVO_PROYECTO, "r");
    *out = NULL;
    if (!f) return 0;
    int n = 0, cap = 0;
    char linea[2048];
    while (fgets(linea, sizeof linea, f)) {
        char *p = linea;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\r' || !*p) continue;
        Entrada e;
        memset(&e, 0, sizeof e);
        if (sscanf(p, "%127s %127s %1023s %64s %79s", e.nombre, e.version, e.origen, e.huella, e.permisos) < 3) continue;
        if (n == cap) { cap = cap ? cap * 2 : 8; *out = realloc(*out, sizeof(Entrada) * (size_t)cap); }
        (*out)[n++] = e;
    }
    fclose(f);
    return n;
}

static int guardar_proyecto(const Entrada *e, int n) {
    /* aparte y luego en su sitio: ni a medias, ni a través de un enlace a otro archivo */
    const char *nuevo = ARCHIVO_PROYECTO ".nuevo";
    remove(nuevo);
    FILE *f = fopen(nuevo, "w");
    if (!f) return 0;
    fprintf(f, "# Los paquetes de este juego. 'lince instalar' (sin nada más) los baja\n"
               "# tal cual: esta versión y con esta huella. Para cambiar de versión:\n"
               "#   lince instalar <origen>@<versión>\n"
               "# nombre  versión  origen  huella (SHA-256)  permisos\n");
    for (int i = 0; i < n; i++)
        fprintf(f, "%s  %s  %s  %s%s%s\n", e[i].nombre, e[i].version, e[i].origen, e[i].huella,
                e[i].permisos[0] ? "  " : "", e[i].permisos);
    if (fclose(f) != 0) { remove(nuevo); return 0; }
    remove(ARCHIVO_PROYECTO);
    return rename(nuevo, ARCHIVO_PROYECTO) == 0;
}

static void huella_de(const char *ruta, char *hex) {
    hex[0] = '\0';
    FILE *f = fopen(ruta, "rb");
    if (!f) return;
    Sha256 s;
    sha256_empezar(&s);
    unsigned char buf[8192];
    size_t r;
    while ((r = fread(buf, 1, sizeof buf, f)) > 0) sha256_mas(&s, buf, r);
    fclose(f);
    unsigned char d[32];
    sha256_acabar(&s, d);
    for (int i = 0; i < 32; i++) sprintf(hex + 2 * i, "%02x", d[i]);
}

/* La dirección de donde se baja: en GitHub, el archivo <nombre>.lince del
   repositorio en esa versión (una etiqueta, una rama o un commit) */
static void direccion(const char *origen, const char *nombre, const char *version, char *out, size_t max) {
    const char *gh = strstr(origen, "github.com/");
    if (gh && !strstr(origen, ".lince")) {
        char repo[512];
        snprintf(repo, sizeof repo, "%s", gh + 11);
        char *git = strstr(repo, ".git");
        if (git) *git = '\0';
        size_t l = strlen(repo);
        if (l && repo[l - 1] == '/') repo[l - 1] = '\0';
        /* LINCE_PAQUETES_RAW: otra raíz (para las pruebas, sin internet) */
        const char *raiz = getenv("LINCE_PAQUETES_RAW");
        snprintf(out, max, "%s/%s/%s/%s.lince", raiz ? raiz : "https://raw.githubusercontent.com",
                 repo, version, nombre);
    } else snprintf(out, max, "%s", origen);
}

/* El nombre es el de un archivo de paquetes/: nada de '/' ni de empezar por '.' */
static int nombre_valido(const char *n) {
    if (!n[0] || n[0] == '.' || n[0] == '-') return 0;
    for (; *n; n++) {
        unsigned char c = (unsigned char)*n;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '.' || c >= 0x80)) return 0;
    }
    return 1;
}

/* Un lince.paquetes puede venir de otra persona: la dirección no lleva nada que
   curl o Windows pudieran tomar por otra cosa, ni '..', que haría que bajara de
   un sitio distinto del que se enseña. */
static int direccion_valida(const char *u) {
    if (!u[0] || u[0] == '-' || strstr(u, "..")) return 0;
    for (const char *c = u; *c; c++) {
        if ((unsigned char)*c <= ' ' || *c == 0x7f || strchr("'\"`$\\<>|^{}[]", *c)) return 0;
        if (*c == '%' && c[1] == '2' && (c[2] | 32) == 'e') return 0;      /* un '.' disfrazado */
    }
    return 1;
}

/* Llama a curl directamente, sin pasar por la consola del sistema: así nada de
   la dirección puede ser una orden. */
static int bajar(const char *url, const char *destino) {
    if (!direccion_valida(url)) return 0;
    remove(destino);        /* si ya había algo ahí (¿un enlace a otro archivo?), no se escribe a través de él */
#ifdef LINCE_WINDOWS
    char u[2100], d[1300];                     /* _spawnlp junta los argumentos sin ponerles comillas */
    snprintf(u, sizeof u, "\"%s\"", url);
    snprintf(d, sizeof d, "\"%s\"", destino);
    if (_spawnlp(_P_WAIT, "curl", "curl", "-s", "-f", "-L", "--proto", "=http,https,file", "-o", d, u, NULL) != 0) return 0;
#else
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        execlp("curl", "curl", "-s", "-f", "-L", "--proto", "=http,https,file", "-o", destino, url, (char *)NULL);
        _exit(127);
    }
    int estado = 0;
    while (waitpid(pid, &estado, 0) < 0 && errno == EINTR) {}
    if (!WIFEXITED(estado) || WEXITSTATUS(estado) != 0) return 0;
#endif
    FILE *f = fopen(destino, "r");
    if (!f) return 0;
    char primera[64] = "";
    int html = fgets(primera, sizeof primera, f) &&
               (!strncmp(primera, "<!DOCTYPE", 9) || !strncmp(primera, "<html", 5));
    fclose(f);
    if (html) { remove(destino); return 0; }
    return 1;
}

/* Lo que pide un paquete ya bajado. 0 (y lo dice) si no es Lince bien escrito. */
static int mirar_permisos(const char *ruta, const char *nombre, Permisos *p) {
    char *codigo = interprete_leer_fuente(ruta), msg[1200];
    int linea;
    if (!codigo) { fprintf(stderr, "❌ No pude leer '%s'.\n", nombre); return 0; }
    int mal = lsp_comprobar_sintaxis(codigo, &linea, NULL, NULL, msg, sizeof msg);
    if (mal) fprintf(stderr, "❌ '%s' tiene un error de sintaxis en la línea %d: no lo instalo.\n   %s\n", nombre, linea, msg);
    else permisos_de(codigo, p);
    free(codigo);
    return !mal;
}

static int decir_que_si(void) {
    printf("\n¿Instalar? [s/N] ");
    fflush(stdout);
    char resp[8];
    return fgets(resp, sizeof resp, stdin) && (resp[0] == 's' || resp[0] == 'S');
}

/* Baja 'e' a paquetes/; con huella, tiene que ser esa. Con 'preguntar',
   cuenta lo que pide y espera el sí; si no, no puede pedir más de lo apuntado.
   1 si va bien, 0 si falla y -1 si se dice que no. */
static int bajar_entrada(Entrada *e, int comprobar, int preguntar) {
    char url[2048], tmp[1200], destino[1200];
    fflush(stdout);                      /* que lo de stderr salga en su sitio */
    if (!nombre_valido(e->nombre)) { fprintf(stderr, "❌ '%s' no sirve como nombre de un paquete.\n", e->nombre); return 0; }
    crear_dir_si_no_existe("paquetes");
    snprintf(destino, sizeof destino, "paquetes/%s.lince", e->nombre);
    snprintf(tmp, sizeof tmp, "paquetes/.%s.bajando", e->nombre);
    direccion(e->origen, e->nombre, e->version, url, sizeof url);
    if (!bajar(url, tmp)) {
        fprintf(stderr, "❌ No se pudo bajar '%s' (versión %s) de:\n   %s\n", e->nombre, e->version, url);
        return 0;
    }
    char h[65];
    huella_de(tmp, h);
    if (comprobar && e->huella[0] && strcmp(h, e->huella) != 0) {
        remove(tmp);
        fprintf(stderr, "❌ '%s' %s no es el que se apuntó en %s: ha cambiado desde entonces.\n"
                        "   No lo cambio. Si quieres el nuevo, instálalo otra vez:\n"
                        "   lince instalar %s@%s\n", e->nombre, e->version, ARCHIVO_PROYECTO, e->origen, e->version);
        return 0;
    }
    Permisos p;
    if (!mirar_permisos(tmp, e->nombre, &p)) { remove(tmp); return 0; }
    if (preguntar) {
        permisos_contar(&p);
        if (!decir_que_si()) { remove(tmp); return -1; }
    } else if (e->permisos[0]) {
        int antes = permisos_de_texto(e->permisos);
        if (antes < 0 || (p.permisos & ~antes)) {
            char pide[80];
            permisos_a_texto(p.permisos, pide, sizeof pide);
            remove(tmp);
            fprintf(stderr, "❌ '%s' %s pide más de lo apuntado en %s (%s; apuntado: %s).\n"
                            "   No lo instalo. Para verlo y decidir:\n   lince instalar %s@%s\n",
                    e->nombre, e->version, ARCHIVO_PROYECTO, pide, e->permisos, e->origen, e->version);
            return 0;
        }
    }
    permisos_a_texto(p.permisos, e->permisos, sizeof e->permisos);
    remove(destino);
    if (rename(tmp, destino) != 0) { remove(tmp); fprintf(stderr, "❌ No pude guardar %s\n", destino); return 0; }
    snprintf(e->huella, sizeof e->huella, "%s", h);
    return 1;
}

static int instalar_en_proyecto(const char *url, const char *version) {
    Entrada *es;
    int n = leer_proyecto(&es);
    Entrada e;
    memset(&e, 0, sizeof e);
    nombre_desde_url(url, e.nombre, sizeof e.nombre);
    snprintf(e.origen, sizeof e.origen, "%s", url);
    /* sin versión, la de siempre si ya estaba; si no, la rama principal */
    const char *v = version;
    for (int i = 0; i < n && !v; i++) if (strcmp(es[i].nombre, e.nombre) == 0) v = es[i].version;
    snprintf(e.version, sizeof e.version, "%s", v && v[0] ? v : "main");

    printf("\n🐆 Lince — Gestor de paquetes\n\n");
    printf("   Paquete : %s\n", e.nombre);
    printf("   Versión : %s\n", e.version);
    printf("   Origen  : %s\n", e.origen);
    printf("   Para    : este juego (paquetes/%s.lince, apuntado en %s)\n\n", e.nombre, ARCHIVO_PROYECTO);
    int r = bajar_entrada(&e, 0, 1);
    if (r <= 0) {
        if (r < 0) printf("Instalación cancelada.\n\n");
        free(es);
        return r < 0 ? 0 : 1;
    }
    int k = 0;
    while (k < n && strcmp(es[k].nombre, e.nombre) != 0) k++;
    if (k == n) { es = realloc(es, sizeof(Entrada) * (size_t)(n + 1)); n++; }
    es[k] = e;
    if (!guardar_proyecto(es, n)) { fprintf(stderr, "❌ No pude escribir %s\n", ARCHIVO_PROYECTO); free(es); return 1; }
    printf("✅ '%s' %s instalado para este juego (huella %.12s…).\n\n", e.nombre, e.version, e.huella);
    printf("   Úsalo con:\n   importar \"paquete:%s\"\n\n", e.nombre);
    free(es);
    return 0;
}

int paquetes_instalar_proyecto(void) {
    Entrada *es;
    int n = leer_proyecto(&es);
    if (n == 0) {
        free(es);
        fprintf(stderr, "\n❌ Aquí no hay %s con paquetes que instalar.\n"
                        "   Instala uno con: lince instalar <url>@<versión>\n\n", ARCHIVO_PROYECTO);
        return 1;
    }
    printf("\n🐆 Lince — Los paquetes de %s\n\n", ARCHIVO_PROYECTO);
    int mal = 0, cambios = 0;
    for (int i = 0; i < n; i++) {
        char destino[1200], h[65];
        snprintf(destino, sizeof destino, "paquetes/%s.lince", es[i].nombre);
        huella_de(destino, h);
        if (es[i].huella[0] && strcmp(h, es[i].huella) == 0) {
            printf("   ✅ %s %s (ya estaba)%s%s\n", es[i].nombre, es[i].version, es[i].permisos[0] ? " · permisos: " : "", es[i].permisos);
            continue;
        }
        int faltaba = !es[i].huella[0] || !es[i].permisos[0];
        if (bajar_entrada(&es[i], 1, 0) > 0) {
            printf("   ⬇  %s %s · permisos: %s\n", es[i].nombre, es[i].version, es[i].permisos);
            if (faltaba) cambios = 1;             /* se apunta lo que faltaba: la huella o los permisos */
        } else mal++;
    }
    if (cambios) guardar_proyecto(es, n);
    free(es);
    printf("\n");
    return mal ? 1 : 0;
}

/* ¿Es un paquete de este juego? Lo quita de lince.paquetes y de paquetes/ */
static int desinstalar_de_proyecto(const char *nombre) {
    Entrada *es;
    int n = leer_proyecto(&es), k = 0;
    while (k < n && strcmp(es[k].nombre, nombre) != 0) k++;
    if (k == n) { free(es); return -1; }
    memmove(&es[k], &es[k + 1], sizeof(Entrada) * (size_t)(n - k - 1));
    guardar_proyecto(es, n - 1);
    free(es);
    char ruta[1200];
    snprintf(ruta, sizeof ruta, "paquetes/%s.lince", nombre);
    if (nombre_valido(nombre)) remove(ruta);
    printf("\n✅ Paquete '%s' quitado de este juego.\n\n", nombre);
    return 0;
}

/* ─────────────────────────────────────────
   RESOLVER RUTA DE PAQUETE
───────────────────────────────────────── */
/* El directorio de 'archivo' ("" si no tiene) */
static void carpeta_de(const char *archivo, char *out, size_t max) {
    snprintf(out, max, "%s", archivo);
    char *b = strrchr(out, '/');
#ifdef LINCE_WINDOWS
    char *b2 = strrchr(out, '\\');
    if (!b || (b2 && b2 > b)) b = b2;
#endif
    if (b) b[1] = '\0'; else out[0] = '\0';
}

int paquetes_resolver(const char *nombre, char *ruta_out, size_t max) {
    /* Primero los del juego (paquetes/ junto al programa, con la versión de
       lince.paquetes), luego los de la carpeta de trabajo y luego los de
       todos (~/.lince/paquetes) */
    char base[1024];
    const char *principal = interprete_archivo_principal();
    carpeta_de(principal ? principal : "", base, sizeof base);
    for (int k = 0; k < 2; k++) {
        if (k == 1 && !base[0]) break;
        snprintf(ruta_out, max, "%spaquetes/%s.lince", k == 0 ? base : "", nombre);
        FILE *f = fopen(ruta_out, "r");
        if (f) { fclose(f); return 1; }
    }
    char dir[1024];
    dir_paquetes(dir, sizeof(dir));
    snprintf(ruta_out, max, "%s/%s.lince", dir, nombre);
    FILE *f = fopen(ruta_out, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}
static int instalar_en_proyecto(const char *url, const char *version);

int paquetes_instalar(const char *url) {
    /* url@versión, o una carpeta con lince.paquetes: el paquete es del juego */
    const char *barra = strrchr(url, '/');
    const char *arroba = strrchr(barra ? barra : url, '@');
    FILE *proyecto = fopen(ARCHIVO_PROYECTO, "r");
    if (proyecto) fclose(proyecto);
    if (arroba || proyecto) {
        char base[1024];
        snprintf(base, sizeof base, "%.*s", (int)(arroba ? arroba - url : (long)strlen(url)), url);
        return instalar_en_proyecto(base, arroba ? arroba + 1 : NULL);
    }
    char nombre[256];
    nombre_desde_url(url, nombre, sizeof(nombre));

    if (!nombre_valido(nombre) || !direccion_valida(url)) {
        fprintf(stderr, "\n❌ '%s' no sirve como dirección de un paquete.\n\n", url);
        return 1;
    }
    printf("\n🐆 Lince — Gestor de paquetes\n\n");
    printf("   Paquete : %s\n", nombre);
    printf("   Origen  : %s\n", url);

    char dir[1024];
    dir_paquetes(dir, sizeof(dir));
    crear_dir_si_no_existe(dir);

    char destino[1300], tmp[1300], de[2048];
    snprintf(destino, sizeof destino, "%s/%s.lince", dir, nombre);
    snprintf(tmp, sizeof tmp, "%s/.%s.bajando", dir, nombre);

    printf("\n⬇  Descargando '%s'...\n\n", nombre);
    fflush(stdout);
    /* En GitHub, nombre.lince en la rama main o en master */
    direccion(url, nombre, "main", de, sizeof de);
    int bien = bajar(de, tmp);
    if (!bien && strcmp(de, url) != 0) {
        direccion(url, nombre, "master", de, sizeof de);
        bien = bajar(de, tmp);
    }
    if (!bien) {
        fprintf(stderr,
            "\n❌ No se pudo descargar el paquete.\n"
            "   Comprueba que la URL sea correcta y que el archivo\n"
            "   '%s.lince' exista ahí.\n\n", nombre);
        return 1;
    }
    Permisos p;
    if (!mirar_permisos(tmp, nombre, &p)) { remove(tmp); return 1; }
    permisos_contar(&p);
    if (!decir_que_si()) {
        remove(tmp);
        printf("Instalación cancelada.\n\n");
        return 0;
    }
    remove(destino);
    if (rename(tmp, destino) != 0) {
        remove(tmp);
        fprintf(stderr, "\n❌ Error al guardar el paquete.\n\n");
        return 1;
    }

    printf("✅ Paquete '%s' instalado correctamente.\n", nombre);
    printf("   Ubicación: %s\n\n", destino);
    printf("   Úsalo con:\n");
    printf("   importar \"paquete:%s\"\n\n", nombre);
    return 0;
}

/* ─────────────────────────────────────────
   DESINSTALAR
───────────────────────────────────────── */
int paquetes_desinstalar(const char *nombre) {
    if (desinstalar_de_proyecto(nombre) == 0) return 0;
    if (!nombre_valido(nombre)) {
        fprintf(stderr, "\n❌ '%s' no sirve como nombre de un paquete.\n\n", nombre);
        return 1;
    }
    char dir[1024], ruta[1024];
    dir_paquetes(dir, sizeof(dir));
    snprintf(ruta, sizeof(ruta), "%s/%s.lince", dir, nombre);

    FILE *f = fopen(ruta, "r");
    if (!f) {
        fprintf(stderr,
            "\n❌ El paquete '%s' no está instalado.\n\n", nombre);
        return 1;
    }
    fclose(f);

    printf("\n🗑️  Desinstalando '%s'...\n", nombre);
    if (remove(ruta) != 0) {
        fprintf(stderr, "\n❌ No se pudo desinstalar '%s'.\n\n", nombre);
        return 1;
    }
    printf("✅ Paquete '%s' desinstalado.\n\n", nombre);
    return 0;
}

/* ─────────────────────────────────────────
   LISTAR
───────────────────────────────────────── */
int paquetes_listar(void) {
    char dir[1024];
    dir_paquetes(dir, sizeof(dir));

    Entrada *es;
    int np = leer_proyecto(&es);
    if (np > 0) {
        printf("\n🐆 Lince — Paquetes de este juego (%s)\n\n", ARCHIVO_PROYECTO);
        for (int i = 0; i < np; i++) {
            printf("   📦 %-20s %-12s %s\n", es[i].nombre, es[i].version, es[i].origen);
            if (es[i].permisos[0]) printf("      permisos: %s\n", es[i].permisos);
        }
    }
    free(es);

    printf("\n🐆 Lince — Paquetes instalados\n");
    printf("   Directorio: %s\n\n", dir);

    char cmd[2048];
#ifdef LINCE_WINDOWS
    snprintf(cmd, sizeof(cmd), "dir /b \"%s\\*.lince\" 2>nul", dir);
#else
    snprintf(cmd, sizeof(cmd), "ls \"%s\"/*.lince 2>/dev/null", dir);
#endif

    FILE *proc = popen(cmd, "r");
    if (!proc) {
        printf("   (ninguno)\n\n");
        return 0;
    }

    char linea[512];
    int  count = 0;
    while (fgets(linea, sizeof(linea), proc)) {
        /* Extraer solo el nombre sin ruta ni extensión */
        char *nombre = strrchr(linea, '/');
        if (!nombre) nombre = strrchr(linea, '\\');
        if (nombre) nombre++; else nombre = linea;

        char *ext = strstr(nombre, ".lince");
        if (ext) *ext = '\0';

        /* Quitar salto de línea */
        nombre[strcspn(nombre, "\n\r")] = '\0';

        printf("   📦 %s\n", nombre);
        count++;
    }
    pclose(proc);

    if (count == 0)
        printf("   (ninguno)\n");

    printf("\n");
    return 0;
}
