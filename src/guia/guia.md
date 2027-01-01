# Guía de Lince para quien ya sabe programar (persona o IA)

Lince es un lenguaje para videojuegos 2D, en español, interpretado y con tipos opcionales.
Esta guía es lo justo para escribirlo bien a la primera. Lo demás, sin internet:

    lince guia temas             los temas de la especificación
    lince guia tareas            un tema entero
    lince guia juego             las funciones de un módulo
    lince guia juego.colision    una función: cómo se llama y qué hace

**No inventes funciones**: si no estás seguro de que algo existe, búscalo así antes de usarlo.

## Cómo trabajar

1. `lince comprobar --estricto juego.lince` después de cada cambio, hasta que no quede nada. Con
   `--json` da el archivo, la línea y el mensaje de cada problema. No ejecuta el juego.
2. `lince probar` juega el juego solo, sin ventana, y mira que haga lo que tiene que hacer (abajo).
3. `lince formatear juego.lince` al acabar.

`lince juego.lince` abre la ventana y no termina hasta que se cierra: no lo uses para comprobar.

## Lo que se escribe distinto

| En Lince | No |
|---|---|
| `sea x = 1` · `fijo MAX = 9` | `let`, `var`, `const` |
| `funcion f(numero a, texto b = "x"): numero { }` | parámetros o funciones sin tipo |
| `: nulo` si no devuelve nada · `cualquiera` si da igual el tipo | dejarlo sin tipo |
| `si a { } sino si b { } sino { }` | `if`, `else` |
| `para cada numero n en rango(5) { }` (con el tipo) | `para cada n en ...` |
| `para (i = 0; i < 3; i++) { }` | `para (sea i = 0; ...)` |
| `y` · `o` · `no` | `&&`, `||`, `!` |
| `verdadero` · `falso` · `nulo` | `true`, `false`, `null` |
| `"Vidas: {vidas}"` (la llave tal cual: `\{`) | `f"..."`, `${vidas}` |
| `lista.longitud()` · `lista.agregar(x)` | `len(x)`, `.length`, `.push(x)` |
| `lista.eliminar(0)` quita el que está **en ese sitio** | quitar por valor |
| `d["vida"]` para un diccionario · `obj.vida` para un objeto | `d.vida` |
| `mi.x` dentro de una clase · `Persona("Ana")` para crearla | `this`, `self`, `new` |
| `# comentario` | `//`, `/* */` |
| `importar "./enemigos"` (sin `.lince`) | `importar "enemigos.lince"` |

- Un nombre se define una sola vez en su ámbito: para cambiarlo, `x = 2`, sin `sea`.
- Una función va **arriba** de la línea que la llama.
- Los nombres van sin tildes ni ñ. No pueden ser nombres: `lista`, `mi`, `caso`, `otro`, `no`...
- Las listas, los diccionarios y los objetos se comparten; para una copia, `l.copiar()`.
- Al recorrer una lista para quitar elementos, haz otra: `balas = filtrar(balas, funcion(cualquiera b): logico { devolver b["y"] > 0 })`.

## Un juego entero

```lince
importar "juego"
importar "matematica"

fijo ANCHO = 480
fijo ALTO = 640

sea jugador = ANCHO / 2
sea gotas = []
sea puntos = 0
sea vidas = 3
sea falta = 0.0

funcion nueva_gota(): nulo {
    gotas.agregar({"x": matematica.aleatorio(20, ANCHO - 20), "y": -20, "velocidad": 200 + puntos * 5})
}

funcion mover(numero dt): nulo {
    jugador = jugador + juego.direccion("izquierda", "derecha") * 360 * dt
    jugador = matematica.limitar(jugador, 40, ANCHO - 40)
    falta = falta - dt
    si falta <= 0 {
        nueva_gota()
        falta = 0.8
    }
    sea siguen = []
    para cada diccionario g en gotas {
        g["y"] = g["y"] + g["velocidad"] * dt
        si juego.colision([jugador - 40, ALTO - 50, 80, 20], {"centro": [g["x"], g["y"]], "radio": 12}) {
            puntos = puntos + 1
            juego.efecto("moneda")
        } sino si g["y"] > ALTO {
            vidas = vidas - 1
            juego.efecto("golpe")
        } sino {
            siguen.agregar(g)
        }
    }
    gotas = siguen
}

funcion dibujar(): nulo {
    juego.limpiar([20, 24, 48])
    para cada diccionario g en gotas { juego.circulo(g["x"], g["y"], 12, "#5ac8ff") }
    juego.rectangulo(jugador - 40, ALTO - 50, 80, 20, "#ffc850")
    juego.texto("Puntos {puntos}  Vidas {vidas}", 12, 12, {"escala": 3})
    si vidas <= 0 { juego.texto("FIN", ANCHO / 2, ALTO / 2, {"escala": 8, "alinear": "centro"}) }
}

juego.abrir("Gotas", ANCHO, ALTO)
juego.definir_accion("izquierda", ["izquierda", "a", "mando:izquierda"])
juego.definir_accion("derecha", ["derecha", "d", "mando:derecha"])
mientras juego.abierto() {
    si vidas > 0 { mover(juego.dt()) }
    dibujar()
    juego.presentar()
}
escribir("puntos {puntos}")
```

- Todo lo que se mueve se multiplica por `juego.dt()`: los tiempos van en segundos.
- Se dibuja entero en cada fotograma: `limpiar`, dibujar, `presentar`.
- `tecla` es mantenida; `tecla_pulsada`, solo el fotograma en que se pulsa. Con `definir_accion`
  vale igual el teclado que el mando.
- Las opciones van en un diccionario al final. Una mal escrita es un error que dice cuáles hay.
- Colores: `"#ffc850"`, `[r, g, b]` o `[r, g, b, a]`, de 0 a 255.
- No hace falta tener imágenes ni sonidos: `juego.sprite([...])` dibuja con letras y
  `juego.efecto("salto")` suena sin archivos.

## Antes de escribirlo tú, mira si ya está

- **Pantallas:** `cambiar_escena`, `menu`, `dialogo`, `menu_opciones`, `menu_controles`
- **Mapas:** `mapa.crear`, `mapa.tiled`, `mapa.mover` (chocar con las paredes), `mapa.camino`
- **Física:** `fisica.mundo`, `fisica.cuerpo`, `fisica.avanzar`
- **Enemigos:** `pensar`, `seguir`, `huir`, `patrullar`, `en_grupo`
- **Aspecto:** `camara`, `particulas`, `temblor`, `luz` (con sombras: `"muros"`), `filtro`, `suavizar`, `animador`, `huesos`, `video`
- **Varios jugadores en red:** el módulo `red` (`lince guia red`)
- **Novelas visuales, historias con decisiones:** el módulo `historia`; el guion va en un `.historia` (`lince guia historia`)
- **Partida:** `guardar_partida`, `cargar_partida` · **Idiomas:** `traducir`
- **Cosas que duran** (un ataque, una cuenta atrás): una `tarea` con `esperar(0.5)`

## Probarlo sin mirarlo

En `pruebas/prueba_gotas.lince`:

```lince
importar "juego"
importar "pruebas"

sea r = juego.jugar("../gotas.lince", {"guion": ["10:derecha:60"], "capturas": [30, 120]})
pruebas.afirmar("no falla", r["ok"])
pruebas.afirmar("cuenta los puntos", r["salida"].contiene("puntos"))
pruebas.resumen()
```

`"10:derecha:60"` mantiene la flecha derecha desde el fotograma 10 durante 60. Son 60 fotogramas
por segundo y siempre el mismo azar. Las capturas se guardan como PNG en `r["capturas"]`: ábrelas
para ver cómo queda. Si algo falla, el porqué está en `r["error"]`.
