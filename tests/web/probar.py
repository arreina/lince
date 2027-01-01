#!/usr/bin/env python3
"""🐆 Lince — la versión web, comparada con la de siempre.

Cada programa se ejecuta con ./lince y en un navegador (Chrome, con Playwright) y
tiene que escribir lo mismo y dibujar lo mismo en el último fotograma.

    python3 tests/web/probar.py ./lince lince-web [archivo.lince ...]
"""
import functools, glob, http.server, io, json, os, shutil, subprocess, sys, tempfile, threading
from PIL import Image, ImageChops, ImageStat
from playwright.sync_api import sync_playwright

LINCE, WEB = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
FOTOGRAMAS = 90

# Lo que un navegador no puede hacer igual: lanzar otros programas, hilos del
# sistema, otros aparatos de la red, los archivos de fuera del juego o la recarga en caliente
SALTAR = {
    "prueba2": "se hace sus propios archivos", "prueba11": "se hace sus propios archivos", "prueba18": "mira el disco",
    "prueba35": "juega a otro juego del disco", "prueba36": "se hace sus propios archivos",
    "test_archivos": "escribe y lista archivos de la carpeta de las pruebas",
}

def casos():
    if len(sys.argv) > 3:
        return [os.path.abspath(a) for a in sys.argv[3:]]
    r = sorted(glob.glob(RAIZ + "/tests/lince/test_*.lince")) + sorted(glob.glob(RAIZ + "/examples/[0-9]*.lince"))
    return r + [RAIZ + "/examples/17_novela/novela.lince"]

class Servidor(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass

def normal(ruta, tmp, entorno):
    e = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", LINCE_JUEGO_CAPTURA=tmp + "/normal.bmp",
             LINCE_JUEGO_GUARDADO=tmp + "/guardado", HOME=tmp, LANG="es_ES.UTF-8", **entorno)
    p = subprocess.run([LINCE, ruta], capture_output=True, env=e, timeout=120, cwd=os.path.dirname(ruta))
    return p.stdout.decode("utf-8", "replace")

def main():
    tmp = tempfile.mkdtemp(prefix="lince-web-")
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Servidor, directory=tmp))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    mal = bien = saltados = 0
    entorno = {"LINCE_JUEGO_FOTOGRAMAS": str(FOTOGRAMAS), "LINCE_JUEGO_SEMILLA": "7",
               "LINCE_JUEGO_GUION": "10:espacio:3,25:entrar:3,35:derecha:20,50:espacio:3,60:arriba:5"}
    with sync_playwright() as p:
        chrome = next((c for c in ("/usr/bin/google-chrome", "/usr/bin/google-chrome-stable") if os.path.exists(c)), None)
        nav = p.chromium.launch(executable_path=chrome, args=["--no-sandbox", "--use-gl=angle", "--use-angle=swiftshader",
            "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist", "--autoplay-policy=no-user-gesture-required"])
        for ruta in casos():
            nombre = os.path.basename(ruta)[:-6]
            if nombre == "juego": nombre = os.path.basename(os.path.dirname(ruta))
            if nombre in SALTAR or "sistema.ejecutar(" in open(ruta, encoding="utf-8").read():
                saltados += 1
                continue
            for s in ("normal.bmp", "web.bmp"):
                if os.path.exists(f"{tmp}/{s}"): os.remove(f"{tmp}/{s}")
            shutil.rmtree(tmp + "/guardado", ignore_errors=True)
            queda = normal(ruta, tmp, entorno)
            shutil.rmtree(tmp + "/juego", ignore_errors=True)
            r = subprocess.run([LINCE, "repartir", os.path.basename(ruta), "--para", "web", "-o", tmp + "/juego"], capture_output=True,
                               env=dict(os.environ, LINCE_WEB=WEB), timeout=120, cwd=os.path.dirname(ruta))
            if r.returncode:
                print(f"  ❌ {nombre}: no se pudo repartir\n{r.stdout.decode()}{r.stderr.decode()}"); mal += 1; continue
            tam = Image.open(tmp + "/normal.bmp").size if os.path.exists(tmp + "/normal.bmp") else (800, 600)
            ctx = nav.new_context(viewport={"width": tam[0], "height": tam[1]}, locale="es-ES")
            pag = ctx.new_page()
            salida, avisos = [], []
            pag.on("console", lambda m: (salida if m.type == "log" else avisos).append(m.text))
            pag.on("pageerror", lambda e: avisos.append("ERROR " + str(e)))
            pag.add_init_script("window.LINCE_ENTORNO = " + json.dumps(dict(entorno, LINCE_JUEGO_CAPTURA="/web.bmp", LANG="es_ES.UTF-8")))
            pag.goto(f"http://127.0.0.1:{srv.server_port}/juego/index.html")
            fallo = ""
            try:
                pag.wait_for_function("!document.getElementById('otra').hidden", timeout=90000)
            except Exception:
                fallo = "no acaba"
            b = pag.evaluate("(() => { try { return Array.from(FS.readFile('/web.bmp')); } catch (e) { return null; } })()") if not fallo else None
            aviso = pag.evaluate("document.getElementById('aviso').textContent")
            ctx.close()
            escrito = "\n".join(salida)
            if not fallo and aviso: fallo = aviso
            if not fallo and escrito.strip() != queda.strip():
                x, y = queda.strip().split("\n"), escrito.strip().split("\n")
                k = next((i for i in range(max(len(x), len(y))) if i >= len(x) or i >= len(y) or x[i] != y[i]), 0)
                fallo = f"escribe otra cosa (línea {k + 1}):\n       normal: {x[k] if k < len(x) else '—'}\n       web:    {y[k] if k < len(y) else '—'}"
            if not fallo and os.path.exists(tmp + "/normal.bmp"):
                if not b: fallo = "no dibuja"
                else:
                    i, j = Image.open(tmp + "/normal.bmp").convert("RGB"), Image.open(io.BytesIO(bytes(b))).convert("RGB")
                    if i.size != j.size: fallo = f"mide {j.size} y no {i.size}"
                    else:
                        d = sum(ImageStat.Stat(ImageChops.difference(i, j)).mean) / 3
                        if d > 1.5:
                            fallo = f"dibuja otra cosa (diferencia {d:.1f})"
                            if os.environ.get("GUARDAR"): i.save(f"{os.environ['GUARDAR']}/{nombre}-normal.png"); j.save(f"{os.environ['GUARDAR']}/{nombre}-web.png")
            if fallo:
                mal += 1
                print(f"  ❌ {nombre}: {fallo}")
                for a in [a for a in avisos if "ScriptProcessor" not in a and "GPU stall" not in a][:4]: print("       " + a[:300])
            else:
                bien += 1
                print(f"  ✅ {nombre}")
        nav.close()
    shutil.rmtree(tmp, ignore_errors=True)
    print(f"\n{'❌' if mal else '✅'} Web: {bien} bien, {mal} mal, {saltados} saltados")
    return 1 if mal else 0

sys.exit(main())
