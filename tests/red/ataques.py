"""Datos maliciosos contra una partida de verdad (sala.lince): no tiene que caerse,
ni dejar entrar a quien no toca, ni que uno se haga pasar por otro."""
import json, os, socket, struct, sys, time
P = int(sys.argv[1])
V = b"LINCE-RED-1"
fallos = 0
def mira(que, bien):
    global fallos
    print(f"  {'✅' if bien else '❌'} {que}")
    fallos += not bien
def con(): return socket.create_connection(("127.0.0.1", P), timeout=5)
def trama(t, d=b""): return struct.pack(">I", len(d) + 1) + t + d
def lee(s, seg=3):
    s.settimeout(seg)
    def n(k):
        b = b""
        while len(b) < k:
            x = s.recv(k - len(b))
            if not x: raise EOFError
            b += x
        return b
    l = struct.unpack(">I", n(4))[0]
    d = n(l)
    return d[:1], d[1:]
def cerrada(s, seg=4):
    try:
        while True: lee(s, seg)
    except (EOFError, ConnectionError): return True
    except socket.timeout: return False
def entra(nombre):
    s = con(); s.sendall(trama(b"H", V + b"\nprueba 1\n" + nombre))
    t, d = lee(s)
    return s, t, d

for que, datos in [("basura al azar", os.urandom(4000)), ("un largo enorme", b"\xff\xff\xff\xff" + b"x" * 100), ("un largo de cero", b"\0\0\0\0"),
                   ("un saludo de 60 KB", struct.pack(">I", 60000) + b"H" + b"a" * 59999), ("hablar sin saludar", trama(b"M", b"\0{}")),
                   ("un saludo a medias", trama(b"H", b"LINCE")), ("una petición web", b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")]:
    s = con()
    try: s.sendall(datos)
    except OSError: pass
    mira(f"{que}: cierra", cerrada(s)); s.close()
s = con(); s.sendall(trama(b"H", b"OTRA\nprueba 1\nx")); t, d = lee(s)
mira("otra versión: dice que no", t == b"N" and "versión" in d.decode()); s.close()

esperan = [con() for _ in range(40)]; time.sleep(.3)
for s in esperan: s.close()
time.sleep(.3)
a, t, d = entra("Áli\x1b[2J\n\x00\xff\xc3".encode("latin-1"))
mira("tras 40 conexiones mudas, se puede entrar", t == b"B")
gente = {}
while a and len(gente) < 1:
    t2, g = lee(a); gente[g[0]] = g[1:]
b, t, d2 = entra("Ñu 🐆 \x1b[31m".encode())
t3, g = lee(a)
mira("los nombres llegan sin códigos de control", t3 == b"E" and g[1:].decode() == "Ñu 🐆 [31m")
lleno, t, d = entra(b"tercero")
mira("con la partida llena, dice que no", t == b"N" and "llena" in d.decode()); lleno.close()
for _ in range(2): lee(b)
# el número de quien envía lo pone la partida: aunque el mensaje diga otra cosa
b.sendall(trama(b"M", bytes([0]) + b'{"que": "nada", "de": 1}'))
t, m = lee(a)
mira("nadie se hace pasar por otro", t == b"M" and m[0] == d2[0])
b.sendall(trama(b"M", bytes([1]) + b"[" * 60000)); b.sendall(trama(b"M", bytes([1]) + b"{no es json"))
b.sendall(trama(b"M", bytes([200]) + b"1")); time.sleep(.2)
a.sendall(trama(b"M", bytes([1]) + json.dumps({"que": "eco", "lista": [1]}).encode()))
while True:
    t, m = lee(a)
    if t == b"M": break
mira("JSON roto o hondísimo: se ignora y la partida sigue", json.loads(m[1:])["lista"] == [1])
b.sendall(trama(b"M", b"\1\0\0\0")); mira("un mensaje con ceros: fuera", cerrada(b))
# uno que pide y no lee: se le echa, sin que la memoria crezca sin fin
a.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4096)
grande = trama(b"M", bytes([1]) + json.dumps({"que": "eco", "lista": ["x" * 60000]}).encode())
echado = False
a.settimeout(6)
try:
    for _ in range(400): a.sendall(grande)
except OSError: echado = True
mira("quien pide y no lee, fuera", echado); a.close(); b.close(); time.sleep(.3)
u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
for d in (b"", os.urandom(1200), V + b"?\n" + b"%s%n" * 200): u.sendto(d, ("127.0.0.1", P))
f, t, d = entra(b"fin"); mira("y después de todo, la partida sigue abierta", t == b"B")
f.sendall(trama(b"M", b'\1{"que": "acaba"}')); time.sleep(.5)
sys.exit(1 if fallos else 0)
