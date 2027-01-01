"""La web, la .app de Mac y lo de Steam de 'lince repartir', con piezas de mentira
(las de verdad se prueban en tests/web y en la máquina Mac de la CI).
Uso, en una carpeta con juego.lince e icono.png: otros.py lince"""
import base64, glob, os, plistlib, re, subprocess, sys, zipfile

LINCE, mal = sys.argv[1], 0
AQUI = os.getcwd()

def repartir(*args, **entorno):
    r = subprocess.run([LINCE, "repartir", *args], capture_output=True, env=dict(os.environ, **entorno))
    return r.returncode, (r.stdout + r.stderr).decode("utf-8", "replace")

def prueba(nombre, fn):
    global mal
    try:
        fn()
        print("  ✅ " + nombre)
    except Exception as e:
        mal += 1
        print(f"  ❌ {nombre}: {type(e).__name__} {e}")

def poner(ruta, datos):
    os.makedirs(os.path.dirname(ruta) or ".", exist_ok=True)
    with open(ruta, "wb") as f: f.write(datos)

def leer(ruta):
    with open(ruta, encoding="utf-8") as f: return f.read()

def web():
    poner("fweb/lince.js", b"js"); poner("fweb/lince.wasm", b"wasm"); poner("fweb/version.txt", b"2.0.0")
    poner("fweb/pagina.html", b"<title>{{NOMBRE}}</title>{{ICONO}}|{{ID}}|{{TAM_WASM}}|{{DATOS}}")
    c, t = repartir("juego.lince", "--para", "web", "--nombre", "Uno & <dos>", "-o", "w", LINCE_WEB=AQUI + "/fweb")
    assert c == 0 and "no es de Lince" in t, t
    z = zipfile.ZipFile("w.zip")
    assert sorted(z.namelist()) == ["icono.png", "index.html", "juego.paq", "lince.js", "lince.wasm"], z.namelist()
    h = z.read("index.html").decode()
    assert "<title>Uno &amp; &lt;dos&gt;</title>" in h and "|uno-dos|4|" in h and "dato-" not in h, h
    u = leer(glob.glob("Uno & dos.html")[0])
    assert base64.b64decode(re.search('id="dato-juego.paq">([^<]*)<', u)[1]) == z.read("juego.paq")

def montados():
    poner("arte/uno_1.png", b"png1"); poner("arte/dos.png", b"png2"); poner("bola_3.png", b"png3")
    poner("montado.lince", 'importar "juego"\nsea n = 1\nsea a = "arte/uno_{n}.png"\nsea b = "bola_" + n + ".png"\n'.encode())
    c, t = repartir("montado.lince", "--para", "web", "-o", "mo", LINCE_WEB=AQUI + "/fweb")
    assert c == 0 and "+ arte/uno_1.png" in t and "+ bola_3.png" in t and "dos.png" not in t, t

def mac():
    poner("fmac/lince", b"\xcf\xfa\xed\xfe mac"); poner("fmac/libSDL2.dylib", b"sdl")
    c, t = repartir("juego.lince", "--para", "mac", "--nombre", "La Prueba", "-o", "m", LINCE_MAC=AQUI + "/fmac")
    assert c == 0, t
    z, a = zipfile.ZipFile("m.zip"), "m/La Prueba.app/Contents/"
    assert z.getinfo(a + "MacOS/juego").external_attr >> 16 & 0o111 and z.read(a + "MacOS/juego").endswith(b" mac")
    p = plistlib.loads(z.read(a + "Info.plist"))
    assert p["CFBundleName"] == "La Prueba" and p["CFBundleIdentifier"] == "org.lince.la-prueba", p
    assert z.read(a + "Resources/icono.icns")[:4] == b"icns" and z.read(a + "Resources/juego.paq")[-16:-8] == b"LINCEPAQ"
    assert z.read(a + "Frameworks/libSDL2.dylib") == b"sdl" and b'La Prueba.app"' in z.read(".itch.toml")

def steam():
    for a in ("linux64/libsteam_api.so", "osx/libsteam_api.dylib", "win64/steam_api64.dll"): poner("sdk/redistributable_bin/" + a, b"steam")
    poner("logros.lince", b'importar "steam"\nsteam.lograr("UNO")\nsteam.lograr("UNO")\nsteam.progreso("DOS", 1, 2)\n')
    c, t = repartir("logros.lince", "--steam", "1000", LINCE_STEAMWORKS=AQUI + "/sdk")
    assert c == 0, t
    s = next(x for x in ("windows", "linux", "mac") if os.path.isdir("logros-" + x))
    v, t = leer("logros-steam.vdf"), leer("logros-steam.txt")
    assert '"AppID" "1000"' in v and f'"{ {"windows": 1001, "linux": 1002, "mac": 1003}[s]}"' in v and v.count("ContentRoot") == 1, v
    assert t.count("       UNO\n") == 1 and "       DOS\n" in t, t
    assert glob.glob(f"logros-{s}/**/*steam_api*", recursive=True)

def steam_errores():
    c, t = repartir("logros.lince", "--steam", "1000", HOME=AQUI + "/nada", USERPROFILE=AQUI + "/nada")
    assert c and "partner.steamgames.com" in t, t
    c, t = repartir("logros.lince", "--steam", "abc")
    assert c and "--steam es el número de tu juego en Steam" in t, t

prueba("web: la carpeta, el .zip con index.html en la raíz y el .html único", web)
prueba("los dibujos cuyo nombre se monta en el código van dentro", montados)
if sys.platform != "darwin": prueba("mac: la .app del .zip, con sus permisos, su ficha y su icono", mac)
prueba("steam: la biblioteca, el guion de steamcmd y los logros", steam)
prueba("steam: sin el SDK o sin número, dice qué falta", steam_errores)
sys.exit(1 if mal else 0)
