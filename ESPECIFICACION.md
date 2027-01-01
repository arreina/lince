# 🐆 Lince — Especificación del Lenguaje v2.15

## Filosofía

Lince es un lenguaje de programación **para videojuegos, en español**, implementado en C puro sin dependencias para compilarlo (la ventana, el dibujo, la entrada y el sonido usan SDL2, que se carga al abrir la ventana). Tres pilares:

1. **En español** — la programación no debería requerir saber inglés
2. **Una sola forma** — sin excepciones a las reglas, sin comportamiento implícito
3. **Errores literales** — mensajes claros con número de línea exacto

---

## Palabras clave

| Keyword | Significado |
|---------|-------------|
| `sea` | variable mutable |
| `fijo` | constante |
| `lista` | tipo lista |
| `diccionario` | tipo diccionario |
| `funcion` | función o lambda |
| `generador` | función generadora |
| `producir` | emitir valor desde generador |
| `tarea` | función que corre aparte y puede esperar (solo cuenta delante de un nombre y `(`; no es palabra reservada) |
| `devolver` | return |
| `si` / `sino si` / `sino` | if / else if / else |
| `para` | for clásico |
| `cada` | usado con `para cada` |
| `mientras` | while |
| `romper` / `continuar` | break / continue |
| `hacer` | do (do-while) |
| `elegir` / `caso` / `otro` | switch / case / default |
| `clase` / `extiende` / `implementa` | class / extends / implements |
| `interfaz` | define una interfaz |
| `enumeracion` | define una enumeración |
| `abstracta` / `abstracto` / `estatico` / `sobrescribe` | modificadores de clase y miembro |
| `privado` / `protegido` / `publico` | visibilidad |
| `obtener` / `fijar` | propiedades |
| `es` | operador de comprobación de tipo |
| `mi` | self / this |
| `padre` | llamada al constructor padre |
| `verdadero` / `falso` | true / false |
| `nulo` | null |
| `escribir` | print |
| `leer` | leer del teclado |
| `ref` | parámetro por referencia (`val`, de la 1.x, ya no existe: un parámetro sin nada es por valor) |
| `intentar` / `capturar` / `finalmente` | try / catch / finally |
| `lanzar` | throw |
| `importar` | import |
| `y` / `o` / `no` | and / or / not (`y` y `o` solo entre dos valores: en cualquier otro sitio son nombres, así que `sea y = 10` vale) |

---

## Tipos de dato

| Tipo | Keyword | Ejemplo |
|------|---------|---------|
| Número | `numero` | `3`, `3.14`, `0xff` (hexadecimal), `0b1010` (binario; admite `_`: `0b1111_0000`) |
| Texto | `texto` | `"hola"` |
| Lógico | `logico` | `verdadero`, `falso` |
| Lista | `lista` | `[1, 2, 3]` |
| Diccionario | `diccionario` | `{"clave": valor}` |
| Función | `funcion` | lambdas, funciones como args |
| Sin valor | `nulo` | `nulo` |
| Bytes | — | `bytes.leer("nivel.bin")` (módulo `bytes`) |

---

## Variables y constantes

```lince
sea nombre = "Ana"              # mutable
fijo PI = 3.14159               # constante

sea lista notas = [9, 7, 10]
sea diccionario d = {"nombre": "Ana", "edad": 22}
```

### Con tipo

Delante del nombre puede ir su tipo, como en los parámetros: `numero`, `texto`, `logico`,
`lista`, `diccionario`, `funcion`, `cualquiera` o el nombre de una clase (también
`alias.Clase`, de un `importar ... como`). No es obligatorio:

```lince
sea numero vida = 3
sea texto nombre = "Ana"
fijo logico MODO_FACIL = verdadero
sea Arma arma = nulo
sea geo.Punto centro = geo.Punto(0, 0)
```

- Al ejecutar, el valor tiene que ser de ese tipo (si no, `ErrorTipo`): el inicial y el que se
  le dé después. En un tipo de clase vale un objeto de esa clase (o de una que la extienda o la
  implemente) y `nulo`. Igual en los campos con tipo y en los parámetros.
- `lince comprobar` y el editor avisan, sin ejecutar, cuando más adelante se le da un valor de
  otro tipo (`vida = "mucha"`). A una variable de un tipo de clase se le puede dar `nulo`.
- El tipo y el nombre van en la misma línea.

### Varios nombres de una vez

Con corchetes, cada nombre toma un elemento de una lista; con llaves, el
valor de su clave en un diccionario:

```lince
sea [ancho, alto] = [320, 180]
sea [menor, mayor] = min_max(notas)     # una función que devuelve dos cosas
sea {vida, nombre} = enemigo            # enemigo["vida"], enemigo["nombre"]
fijo [COLUMNAS, FILAS] = [20, 15]
[a, b] = [b, a]                         # sin 'sea': asigna (aquí, intercambia)
```

- En una lista tiene que haber tantos elementos como nombres (si no,
  `ErrorRango`); en un diccionario, cada clave tiene que existir.
- Las listas y diccionarios de dentro se comparten, igual que con `sea x = l[0]`.
- `x` e `y` valen como nombres aquí, que es lo natural en un juego:
  `sea [x, y] = pos` funciona, igual que `sea y = 10` (ver «Operadores»).

### Un nombre se define una sola vez

Definir dos veces el mismo nombre **en el mismo ámbito** es un error, con
`sea`, `fijo`, `funcion`, `generador`, `clase`, `interfaz` o `enumeracion`:

```lince
sea x = 1
sea x = 2        # ❌ Error: ya hay algo llamado 'x' en este ámbito
x = 2            # ✅ así se cambia el valor
```

Tapar un nombre en un ámbito **interior** sí es legal, y es lo normal:

```lince
sea visible = "fuera"

funcion f(): texto {
    sea visible = "dentro"      # ✅ otro ámbito
    devolver visible
}
```

---

## Operadores

| Operador | Significado |
|----------|-------------|
| `+` | suma / concatenación de texto o de listas (`[1, 2] + [3]`) |
| `-` `*` `/` `%` | resta, multiplicación, división, módulo; `*` con un texto o una lista los repite: `"ab" * 3` es `"ababab"`, `[0] * 4` es `[0, 0, 0, 0]` (también `3 * "ab"`); las listas y diccionarios de dentro salen copiados, así que `[[0] * 3] * 3` son tres filas distintas |
| `++` `--` | incremento / decremento, como sentencia: `i++`, `mi.vidas--`, `puntos[j]++` |
| `+=` `-=` `*=` `/=` `%=` | operar y guardar: `x += 5` es `x = x + 5` |
| `==` `!=` `<` `>` `<=` `>=` | comparación (`==` compara listas y diccionarios por lo que tienen: `[1, 2] == [1, 2]`; dos objetos son iguales si son el mismo, o según su método `igual`; `<` y `>` entre textos, en orden alfabético) |
| `y` `o` `no` | lógicos |
| `??` | `x ?? otro`: `x`, o `otro` si `x` es `nulo` (solo `nulo`: `0`, `""` y `falso` se quedan) |
| `?.` | `x?.campo`, `x?.metodo()`: `nulo` si `x` es `nulo`, en vez de un error |

**Textos en orden alfabético.** `<`, `>`, `<=`, `>=` y `ordenar()` ordenan los textos como un
diccionario: sin distinguir mayúsculas, cada vocal con tilde junto a la misma sin tilde, y la ñ
entre la n y la o. Los signos y las cifras van antes que las letras (y se comparan cifra a cifra:
`"10" < "9"`). Si dos textos solo se distinguen por las tildes o las mayúsculas, va antes el que
no las lleva:

```lince
escribir("nube" < "ñu")          # verdadero
escribir("Zorro" < "árbol")      # falso: la á es una a
escribir(["oso", "Ñu", "árbol", "Zorro", "nube"].ordenar())   # ["árbol", "nube", "Ñu", "oso", "Zorro"]
```

**Cuando algo puede ser `nulo`.** `??` da un valor por defecto, y `?.` lee un campo o llama a un
método solo si hay objeto. La parte de la derecha de `??` solo se calcula si hace falta, y `?.`
vale para un paso: en una cadena se pone en cada uno que pueda faltar.

```lince
sea nombre = jugador.arma?.nombre ?? "sin arma"
enemigo?.atacar()                    # no hace nada si no hay enemigo
sea x = nivel?.jefe?.vida ?? 0
```

Con `?.` se lee, pero no se asigna: `x?.vida = 3` es un error de sintaxis.

`y` y `o` son operadores solo entre dos valores; fuera de ahí son nombres normales, porque en un
juego `x` e `y` salen en cada línea:

```lince
sea y = 10
si x > 0 y y > 0 { y = y - 1 }          # el primer 'y' es el operador; los demás, la variable
si vivo y
   tiene_llave { abrir() }              # partida en dos líneas: la 'y' al final de la primera
```

Una línea que empieza por `y` u `o` sigue la condición de la anterior, salvo que detrás venga `=`,
`+=`, `++`, `.`, `[` o `(`: entonces es la variable (`y = 3`).

En un `si`, un `mientras` o con `y`, `o` y `no`, cuentan como falso `falso`, `nulo`, `0`, el texto
vacío `""` y una lista, un diccionario o unos bytes vacíos; todo lo demás cuenta como verdadero
(`si enemigos { ... }` entra solo si queda alguno).

---

## Funciones

```lince
funcion nombre([ref] tipo param, ...): tipo_retorno {
    devolver valor
}
```

### Con valores por defecto

```lince
funcion saludar(texto nombre, texto saludo = "Hola"): texto {
    devolver saludo + ", " + nombre
}
saludar("Ana")                # "Hola, Ana"
saludar("Ana", "Buenos días") # "Buenos días, Ana"
```

### Lambdas

```lince
sea doble = funcion(numero x): numero { devolver x * 2 }
escribir(doble(5))  # 10
```

### Funciones como argumentos

```lince
funcion aplicar(numero x, funcion f): numero { devolver f(x) }
escribir(aplicar(5, doble))  # 10
```

Se puede llamar a cualquier cosa que dé una función, no solo a un nombre: una lista de
ataques, un diccionario de acciones, lo que devuelve otra función o un campo de un objeto.

```lince
golpes[i](fuerza)
acciones["saltar"]()
sumador(2)(3)
enemigo.al_morir()          # una función guardada en el campo (si la clase no tiene ese método)
```

El `(` va en la misma línea que lo que se llama: uno al principio de la línea siguiente
empieza otra expresión.

Dos funciones son iguales (`==`) si son la misma: la misma declaración, o la misma lambda
guardada en dos sitios. Dos lambdas escritas igual son distintas.

### Asignación compuesta

`+=`, `-=`, `*=`, `/=` y `%=` operan y guardan en un solo paso, en
variables, elementos y campos:

```lince
x += vx * dt            # x = x + vx * dt
puntos *= 2
nombre += "!"           # con texto, concatena
vidas[jugador] -= 1     # en una lista o un diccionario
mi.energia += 10        # en un campo
pos += Vector(1, 0)     # con objetos, usa el método 'sumar' de su clase
```

El índice y el objeto se calculan una sola vez (`l[f()] += 1` llama a `f`
una vez). En un diccionario la clave tiene que existir: `d["nueva"] += 1`
da `ErrorRango`.

### Reglas

- Todo parámetro tiene tipo declarado; `cualquiera` acepta un valor de cualquier tipo
  (`cualquiera v`, y también como tipo de retorno), y con `es` se mira cuál es
- Toda función declara su tipo de retorno
- Asignar a un parámetro dentro de la función no cambia nada fuera, salvo si lleva delante
  `ref`: entonces lo que valga al acabar la función pasa a la variable que se le dio. (En la
  1.x se podía poner `val` delante, que era lo mismo que no poner nada; en la 2.0 ya no existe,
  y `lince migrar` lo quita.)

  ```lince
  funcion intercambiar(ref numero a, ref numero b): nulo {
      sea t = a
      a = b
      b = t
  }
  intercambiar(x, y)          # ahora x e y están cambiadas
  ```

  Si a un `ref` se le da algo que no es una variable (un número, una expresión), no hay
  dónde devolverlo y se queda como uno normal.
- Las listas, los diccionarios y los objetos se comparten siempre, con `ref` o sin él:
  si la función añade algo a una lista, se ve fuera (para no tocarla, `l.copiar()`)
- Parámetros con valor por defecto van al final
- Recursión limitada a 500 niveles → `ErrorRecursion` capturable

---

## Funciones integradas

Sin necesidad de `importar`:

```lince
escribir("Hola")           # imprime en pantalla
leer("¿Tu nombre? ")       # lee del teclado

a_numero("3.14")           # texto → número (los espacios de alrededor no cuentan: " 3 " es 3)
a_texto(42)                # número → texto (una lista o un diccionario, como los escribe escribir)
a_logico(1)                # valor → lógico

argumentos()               # lista de args de línea de comandos

rango(5)                   # 0, 1, 2, 3, 4 (para 'para cada')
rango(1, 6)                # 1, 2, 3, 4, 5
rango(0, 10, 2)            # 0, 2, 4, 6, 8
rango(10, 0, -1)           # 10, 9, ..., 1

esperar()                  # en una tarea: hasta el fotograma siguiente
esperar(0.5)               # hasta que pase medio segundo
esperar(otra_tarea)        # hasta que acabe; da lo que devolvió

mapear(lista, funcion)     # aplica función a cada elemento
filtrar(lista, funcion)    # filtra según condición
reducir(lista, inicial, f) # acumula un valor
```

`mapear`, `filtrar` y `reducir` aceptan una lista, un generador (también `rango()`) o unos
bytes, y devuelven una lista (o el valor acumulado): `filtrar(rango(100), es_primo)`. Un
generador se recorre entero antes; si da más de un millón de valores (uno que no acaba nunca)
es un error, y lo que hay que hacer es recorrerlo con `para cada` y `romper`.

---

## Control de flujo

### Condicional

```lince
si condicion {
    ...
} sino si condicion {
    ...
} sino {
    ...
}
```

### `si` que da un valor

Con una sola expresión en cada rama, un `si` también vale como valor, y
`sino` es obligatorio (si no, no habría valor cuando la condición falla):

```lince
sea lado = si vel < 0 { -1 } sino { 1 }
sea nota = si n >= 9 { "sobresaliente" } sino si n >= 5 { "aprobado" } sino { "suspenso" }
juego.texto("{puntos} {si puntos == 1 { "punto" } sino { "puntos" }}", 10, 10)
```

Solo se evalúa la rama que toca. Cada rama lleva una expresión, no
sentencias; para más, el `si` de siempre.

### Elegir / Caso

```lince
elegir expresion {
    caso valor1 { ... }
    caso valor2 { ... }
    otro        { ... }   # opcional
}
```

Cada caso se compara con `==`, así que funciona con números, textos,
lógicos, `nulo`, enumeraciones y también con listas y diccionarios (por lo
que tienen). Si el sujeto y el caso son de tipos distintos, no casan.

### Bucles

```lince
# For clásico
para (i = 0; i < 10; i++) { ... }

# While
mientras condicion { ... }

# Do-while
hacer { ... } mientras (condicion)

# Para cada — listas, generadores, diccionarios, texto
para cada numero n en lista { escribir(n) }
para cada texto clave en diccionario { escribir(clave) }
para cada texto c en "hola" { escribir(c) }
```

El incremento del `para` clásico también puede ser `i += 2`, `i -= 5`,
`i *= 2`...: `para (i = 0; i < 100; i += 10) { ... }`.

### `romper` y `continuar`

`romper` sale del bucle en el que está; `continuar` se salta lo que queda de
la vuelta y pasa a la siguiente (en el `para` clásico, después del
incremento; en `hacer`, después de mirar la condición):

```lince
para cada enemigo e en enemigos {
    si e["muerto"] { continuar }      # este no cuenta
    si colision(jugador, e) {
        vidas -= 1
        romper                        # con un golpe por fotograma basta
    }
}
```

- Con bucles uno dentro de otro, solo sale del de **dentro**.
- Dentro de un `elegir`, sale del bucle que lo rodea (no hay que "romper"
  cada `caso`, que nunca siguen de uno a otro).
- Un `finalmente` se ejecuta igual, aunque se salga con `romper`.
- Fuera de un bucle es un error de sintaxis. Una función definida dentro de
  un bucle tampoco puede romperlo: el bucle es de quien la llama.

---

## Listas

```lince
sea lista nums = [1, 2, 3]
nums[0]              # acceso — devuelve 1
nums[-1]             # último elemento
nums[0] = 99         # asignación

# Modifican la lista
nums.agregar(4)
nums.eliminar(0)        # por índice
nums.insertar(1, 99)    # índice y valor

# Consultan, sin modificar
nums.longitud()
nums.contiene(3)
nums.posicion(3)        # índice, o -1 si no está

# Devuelven una lista nueva — la original no se toca
nums.ordenar()
nums.invertir()
nums.copiar()
nums + [4, 5]           # las dos seguidas, en una lista nueva
```

`ordenar()` usa el orden natural: números por valor, textos
alfabéticamente (como `<`: ver «Operadores»). Para otro criterio se le pasa una función comparadora
que devuelve un número negativo si el primer elemento va antes, positivo
si va después y cero si da igual:

```lince
# De mayor a menor
nums.ordenar(funcion(numero a, numero b): numero {
    devolver b - a
})
```

La ordenación es estable: los elementos equivalentes conservan el orden
que tenían.

La regla general de los métodos de lista: los que **añaden o quitan**
modifican la lista, y los que **transforman** devuelven una copia nueva.
Conviene recordarlo porque las listas se pasan compartidas a las
funciones, así que `copiar()` es la forma de trabajar sin tocar la
original.

---

## Diccionarios

```lince
sea diccionario d = {"nombre": "Ana", "edad": 22}
d["nombre"]
d["ciudad"] = "Madrid"
d.contiene("nombre")
d.longitud()
d.eliminar("edad")

d.claves()              # ["nombre", "ciudad"]
d.valores()             # ["Ana", "Madrid"]
```

Las claves son textos o **números**: `{1: "uno", 2: "dos"}`, `d[3] = "tres"`. Un número y su
texto son claves distintas (`d[1]` no es `d["1"]`), y `1` y `1.0` son la misma. `claves()` y
`para cada` devuelven las numéricas como números; al pasar a JSON (`json.texto`) salen como texto,
que es lo único que admite JSON.

```lince
sea premios = {1: "oro", 2: "plata", 3: "bronce"}
escribir(premios[puesto])
```

`claves()` y `valores()` devuelven listas en el orden en que se metieron,
así que se pueden ordenar, contar o pasar a otra función como cualquier
otra lista:

```lince
para cada texto clave en d.claves().ordenar() {
    escribir(clave + ": " + d[clave])
}
```

---

## Texto con valores dentro

Entre llaves, dentro de un texto, va cualquier expresión, y su valor se
escribe en ese sitio tal como lo haría `escribir`:

```lince
escribir("Vidas: {vidas}")
escribir("{nombre} tiene {puntos * 10} puntos")
juego.texto("Nivel {nivel + 1} de {niveles.longitud()}", 10, 10)
escribir("posición {pos}")      # un objeto se escribe con su a_texto()
```

Es lo mismo que sumar trozos (`"Vidas: " + vidas`), pero se lee mejor y no
hace falta `a_texto`.

- Para escribir una llave tal cual se pone `\{`: `"\{\"x\": {x}}"` da
  `{"x": 5}`. La `}` sola no hace falta escaparla.
- Unas llaves vacías, `{}`, se quedan como están (`texto.formato` las usa).
- Si lo de dentro no es una expresión (por ejemplo, JSON escrito sin `\{`),
  el error lo dice y recuerda lo de `\{`.

## Texto — métodos

```lince
s.longitud()
s.mayusculas()
s.minusculas()
s.recortar()            # sin espacios, tabuladores ni saltos de línea en los extremos
s.contiene("algo")
s.reemplazar("a", "b")
s.dividir(",")          # "a,b".dividir(",") es ["a", "b"]
s.posicion("ol")        # dónde está (en caracteres), o -1
s.contar("a")           # cuántas veces está
s.extraer(1, 3)         # los caracteres del 1 al 3 (sin el 3)
s.empieza_con("ho")     # también s.termina_con("la")
s.invertir()            # "aloh"
s.a_lista()             # ["h", "o", "l", "a"]
s.es_numero()           # "12" sí, "1a" no; también s.es_letra()
s.rellenar_izq(5, "0")  # "00042"; también s.rellenar_der(5, ".") y s.centrar(9, "-")
s[0]                    # carácter por índice
s[-1]                   # último carácter
```

Todo lo que se hace con un texto es un método suyo. En la 1.x algunas eran funciones del módulo
`texto` (`texto.dividir(s, ",")`...); `lince migrar` las cambia solas.

El texto se guarda en UTF-8 y se trabaja **por caracteres, no por
bytes**, que es lo que se espera escribiendo en español:

```lince
sea palabra = "niño"
palabra.longitud()      # 4, no 5
palabra[2]              # "ñ"
palabra.mayusculas()    # "NIÑO"
```

Las vocales acentuadas y la ñ ocupan dos bytes, pero cuentan como una
sola letra en `longitud()`, al indexar, al recorrer con `para cada` y en
los anchos de `rellenar_izq`, `rellenar_der` y `centrar`. El cambio de
mayúsculas y minúsculas también las respeta: `á` ↔ `Á`, `ñ` ↔ `Ñ`.

Eso sí, una letra con tilde es una letra **distinta** de la misma sin
tilde: `"á" != "a"`. Por eso `"Dábale arroz a la zorra el abad"` no sale
palíndromo tal cual — para eso habría que quitar los acentos primero.

Los métodos y el índice valen también sobre un texto escrito tal cual, no
sólo sobre una variable, igual que ya pasaba con una lista
(`[3, 1, 2].ordenar()`):

```lince
escribir("hola".mayusculas())        # "HOLA"
escribir("camión"[4])                # "ó"
si "hola mundo".contiene("mundo") { ... }
```

El `[` tiene que ir en la misma línea que el texto: uno al principio de la
línea siguiente empieza otra sentencia, como con el `(` de una llamada.
Así una desestructuración escrita debajo (`[a, b] = [b, a]`) no se toma
por un índice de la línea de arriba.

---

## Clases

```lince
clase Persona {
    funcion crear(texto nombre, numero edad): nulo {
        mi.nombre = nombre
        mi.edad   = edad
    }
    funcion saludar(): texto {
        devolver "Hola, soy " + mi.nombre
    }
}

sea p = Persona("Ana", 22)
escribir(p.saludar())
```

### Herencia

```lince
clase Empleado extiende Persona {
    funcion crear(texto nombre, numero edad, texto empresa): nulo {
        padre(nombre, edad)
        mi.empresa = empresa
    }
    funcion saludar(): texto {
        devolver "Hola, trabajo en " + mi.empresa
    }
}
```

### Reglas

- `crear` es el constructor — siempre devuelve `nulo`
- `mi` representa la instancia actual
- `padre(args)` llama al constructor del padre
- Los métodos del padre se heredan y pueden sobreescribirse
- Se puede heredar en cadena

### Campos declarados

Además de crearlos con `mi.x = ...`, una clase puede declarar sus campos con
`sea` / `fijo`, con valor inicial opcional. Se inicializan antes de `crear`.

```lince
clase Cuenta {
    sea titular = "anónimo"
    fijo MONEDA = "EUR"        # constante: no se puede reasignar
    sea saldo                  # sin valor inicial: empieza en nulo
    sea numero intereses = 0   # con tipo, como una variable
}
```

Los campos que no se declaran siguen funcionando, y son públicos.

### Visibilidad

Delante de un método o de un campo se escribe `publico` (por defecto),
`privado` o `protegido`:

```lince
clase Cuenta {
    privado sea saldo = 0
    protegido funcion auditar(): nulo { ... }
    privado funcion crear(): nulo { ... }      # constructor privado
}
```

- **`privado`**: sólo lo ve el código escrito dentro de la propia clase.
- **`protegido`**: lo ve también el código de sus subclases.
- Saltarse la visibilidad lanza un **`ErrorAcceso`**, capturable como cualquier error.
- La visibilidad es de **clase**, no de instancia: un método puede leer el
  campo privado de *otro* objeto de su misma clase.
- Una lambda definida dentro de un método conserva su visibilidad, aunque se
  llame más tarde desde fuera.
- Un constructor privado sólo se puede llamar desde la propia clase: sirve
  para el patrón *singleton* o para obligar a usar un método estático.

### Miembros estáticos

`estatico` los hace de la clase y no de cada objeto. Se usan con el nombre de
la clase:

```lince
clase Contador {
    estatico sea cuenta = 0
    estatico fijo LIMITE = 100
    estatico funcion subir(): numero {
        Contador.cuenta = Contador.cuenta + 1
        devolver Contador.cuenta
    }
}
escribir(Contador.subir())
```

- Un método estático no tiene `mi`.
- Las subclases heredan los estáticos: `SubContador.subir()` funciona.
- Un método estático se llama con `Clase.metodo()`, no sobre un objeto.

### Clases y métodos abstractos

```lince
abstracta clase Figura {
    abstracto funcion area(): numero          # sin cuerpo
    funcion describir(): texto { devolver "área " + mi.area() }
}
```

- Una clase `abstracta` no se puede instanciar.
- Un método `abstracto` no tiene cuerpo, y toda subclase **concreta** está
  obligada a implementarlo (error al declararla si no lo hace).

### `sobrescribe`

`sobrescribe funcion area()` declara que el método reemplaza uno del padre.
Es opcional, pero si el padre no tiene ese método, Lince da error al declarar
la clase: así una errata en el nombre no crea un método nuevo en silencio.

### Propiedades

`obtener` y `fijar` dan acceso con sintaxis de campo y permiten validar:

```lince
clase Persona {
    privado sea _edad = 0
    obtener edad(): numero { devolver mi._edad }
    fijar edad(numero v): nulo {
        si v < 0 { lanzar Error("edad negativa") }
        mi._edad = v
    }
}
sea p = Persona()
p.edad = 30            # llama a 'fijar edad'
escribir(p.edad)       # llama a 'obtener edad'
```

Una propiedad con `obtener` y sin `fijar` es de sólo lectura. No pongas a un
campo el mismo nombre que a una propiedad, porque gana uno u otro según cómo
se escriba el campo: uno declarado con `sea v` tapa a la propiedad, mientras
que un `mi.v = ...` dentro de un método llama a su `fijar` (y es un
`ErrorTipo` si la propiedad es de sólo lectura, porque no hay dónde
guardarlo).

### Operadores y `a_texto`

Una clase decide qué significan los operadores con métodos de estos nombres
(los de un argumento):

| Operador | Método |
|----------|--------|
| `+` `-` `*` `/` `%` | `sumar` `restar` `multiplicar` `dividir` `modulo` |
| `==` / `!=` | `igual` (sin él, dos referencias al mismo objeto son iguales) |
| `<` | `menor` |
| `>` | `mayor`, o derivado de `menor` e `igual` |
| `<=` | `menor_igual`, o `menor` o `igual` |
| `>=` | `mayor_igual`, o no `menor` |

El método `a_texto()` (sin argumentos) decide cómo se escribe el objeto con
`escribir` y al concatenarlo con un texto.

### Comprobar el tipo: `es`

```lince
si figura es Cuadrado { ... }       # clase (o subclase)
si figura es Forma { ... }          # interfaz implementada
si x es numero { ... }              # numero, texto, logico, lista, diccionario, nulo, funcion
si error es ErrorTipo { ... }
```

Se escribe `no (x es Tipo)` para negarlo: `no x es Tipo` se lee como `(no x) es Tipo`.

---

## Interfaces

```lince
interfaz Forma {
    funcion area(): numero
    funcion describir(): texto
}

clase Rectangulo implementa Forma {
    funcion crear(numero ancho, numero alto): nulo {
        mi.ancho = ancho
        mi.alto  = alto
    }
    funcion area(): numero { devolver mi.ancho * mi.alto }
    funcion describir(): texto { devolver "Rectángulo" }
}
```

### Múltiples interfaces

```lince
clase Cuadrado implementa Forma, Serializable { ... }
```

### Reglas

- Una interfaz declara firmas sin implementación
- Si falta algún método, Lince lanza un error al definir la clase
- Una clase puede `extiende` y `implementa` a la vez
- Permiten polimorfismo sin herencia

### Métodos por defecto

Una interfaz puede dar el cuerpo de un método. La clase que la implementa lo
recibe si no tiene uno propio (ni heredado), lo que permite compartir código
entre clases sin herencia múltiple:

```lince
interfaz Saludable {
    funcion nombre(): texto
    funcion saludar(): texto { devolver "hola " + mi.nombre() }
}
```

---

## Enumeraciones

```lince
enumeracion Color { Rojo Verde Azul }

sea c = Color.Rojo
escribir(c)            # "Color.Rojo"

si c == Color.Rojo { escribir("Es rojo") }

elegir c {
    caso Color.Rojo  { escribir("rojo") }
    caso Color.Verde { escribir("verde") }
    otro             { escribir("otro") }
}
```

### Con valor, y recorrerlas

```lince
enumeracion Direccion {
    Arriba = [0, -1]
    Abajo = [0, 1],
    Izquierda = [-1, 0], Derecha = [1, 0]      # espacios, saltos de línea o comas
}

sea d = Direccion.Izquierda
escribir(d.nombre)     # "Izquierda"
escribir(d.indice)     # 2: su posición
escribir(d.valor)      # [-1, 0]; sin '=', el valor es su posición

para cada Direccion dir en Direccion {
    escribir(dir.nombre + ": " + dir.valor)
}
```

### Reglas

- Los valores son constantes: ni se cambian ni se añaden. `Estado.Volando` es un error que
  dice qué valores tiene `Estado`
- Cada valor se escribe como su texto, `"Estado.Quieto"` (en `escribir`, al sumarlo a un
  texto, dentro de `"{e}"` y en `json.texto`), y es igual a otro valor igual y a ese texto:
  `e == "Estado.Quieto"`. Así un valor guardado se sigue reconociendo tras recargar el
  programa en caliente
- `e es Estado` dice si `e` es un valor de esa enumeración. Un parámetro puede declararse
  `Estado e`, y `texto e` también lo acepta
- Como clave de un diccionario cuenta su texto: `veces[Estado.Quieto] = 1` es la clave
  `"Estado.Quieto"`
- **Aviso de `elegir`**: si un `elegir` sin `otro` tiene todos sus casos de la misma
  enumeración (del mismo archivo o de uno importado con `importar "./..."`, también con
  `como`) pero le faltan
  valores, Lince avisa al empezar,
  con `lince comprobar` y en el editor. Lo normal es que se haya añadido un valor y se haya
  olvidado ahí:

  ```
  ⚠️  Aviso en línea 12: este 'elegir' no trata Estado.Saltando ni Estado.Golpeando: añádelos, o pon 'otro { }' si no hace falta.
  ```

---

## Generadores

```lince
generador contar(numero hasta): numero {
    sea i = 0
    mientras i < hasta {
        producir i
        i = i + 1
    }
}

para cada numero n en contar(5) {
    escribir(n)   # 0, 1, 2, 3, 4
}
```

### `rango()` — generador integrado

```lince
rango(5)          # 0, 1, 2, 3, 4
rango(1, 6)       # 1, 2, 3, 4, 5
rango(0, 10, 2)   # 0, 2, 4, 6, 8
rango(10, 0, -1)  # 10, 9, ..., 1
```

Los números se calculan según se recorren: `rango(1000000)` no ocupa memoria.

### Reglas

- `generador` declara una función generadora en vez de `funcion`
- `producir` da un valor a quien recorre el generador, y el generador se queda parado
  ahí hasta que le pida el siguiente: los valores salen de uno en uno, según se usan
- Los generadores se usan con `para cada`. Guardado en una variable (`sea g = contar(10)`),
  un generador sigue por donde iba: si un bucle sale con `romper`, el siguiente `para cada`
  sobre `g` continúa con el valor siguiente, y cuando acaba ya no da más. `rango()` se puede
  recorrer las veces que se quiera
- No tienen límite de valores: uno puede no acabar nunca (`mientras verdadero { producir n }`).
  Si el bucle sale antes (`romper`, `devolver` o un error) y el generador no está guardado en
  ninguna variable, se para y se ejecutan sus `finalmente`; uno guardado se para cuando se
  suelta (`g = nulo`)
- Dentro de un generador no se puede `esperar()`: quien espera es quien lo recorre

---

## Tareas

Una tarea es código que puede pararse a esperar sin parar el resto del programa: las
cosas que pasan a lo largo del tiempo se escriben en orden, como se piensan, en vez de
con variables que recuerden por qué paso se va.

```lince
tarea ataque_jefe() {
    jefe.animar("cargar")
    esperar(0.8)                 # solo se para esta tarea: el juego sigue
    para (i = 0; i < 3; i++) {
        disparar(jefe.x, jefe.y)
        esperar(0.2)
    }
    mientras no jefe.en_suelo { esperar() }
}

ataque_jefe()                    # empieza ya, y sigue sola en cada fotograma
```

- `tarea nombre(parámetros) { ... }` se declara como una función; el tipo de retorno
  (`: tipo`) es opcional. Llamarla la **empieza**: corre hasta su primer `esperar` y la
  llamada devuelve la tarea
- `esperar()` la deja aparcada en esa línea hasta el fotograma siguiente;
  `esperar(segundos)`, hasta que pase ese tiempo; `esperar(otra_tarea)`, hasta que la otra
  acabe, y da lo que devolvió con `devolver`. Después sigue justo donde estaba, con sus
  variables
- Se puede esperar en cualquier función a la que llame la tarea, y así repartir una
  tarea larga en trozos:

  ```lince
  funcion caminar_hasta(ref Enemigo e, numero x): nulo {
      mientras e.x < x {
          e.x += 60 * juego.dt()
          esperar()
      }
  }
  tarea patrulla(ref Enemigo e) {
      mientras verdadero {
          caminar_hasta(e, 300)
          esperar(1)
          caminar_hasta(e, 500)
      }
  }
  ```
- Puede haber muchas a la vez (una por enemigo, una para el diálogo...): cada una va a su
  ritmo, en el orden en que empezaron
- Un método también puede ser una tarea, con `mi`: `tarea patrullar() { ... }` dentro de la
  clase, y `enemigo.patrullar()` la empieza (`crear` no puede serlo)
- Una tarea **sin nombre** se escribe como una lambda, y se empieza al llamarla:
  `sea parpadeo = tarea(numero veces) { ... }` y luego `parpadeo(3)`
- En un parámetro, `tarea t` solo acepta una tarea
- `t.terminada()` dice si ha acabado; `t.parar()` la para: se deshace desde donde esperaba,
  ejecutando sus `finalmente` (un `capturar` no lo captura). `t es tarea` comprueba el tipo
- Un error dentro de una tarea, antes de su primer `esperar`, le llega a quien la llamó;
  después, a quien la hace avanzar (en un juego, `juego.presentar()`), con la línea de la
  tarea
- **En un juego** avanzan solas una vez por fotograma, al llamar a `juego.presentar()`
  y antes de mostrarlo, así que lo que dibujen sale en ese fotograma. `esperar(segundos)`
  cuenta el tiempo del juego: se para con `congelar()` y va más despacio con
  `velocidad()`. Fuera de una tarea no se puede `esperar` (el bucle del juego no se puede
  parar)
- **Sin juego**, `esperar` fuera de una tarea es lo que las hace avanzar, a 60 vueltas por
  segundo y con el reloj de verdad: `esperar(t)` espera a que acabe `t`
- Las que quedan al acabar el programa, o al recargarlo, se paran (con sus `finalmente`)
- Por dentro, cada tarea tiene su propia pila: pasar de una a otra cuesta alrededor de un
  microsegundo, y mil tareas esperando ocupan unos 16 MB

---

## Manejo de errores

```lince
intentar {
    lanzar ErrorRango("fuera de rango")
} capturar (ErrorRango e) {
    escribir("Rango: " + e.mensaje)
} capturar (error e) {
    escribir("General: " + e.mensaje)
} finalmente {
    escribir("Siempre se ejecuta")
}
```

Un `intentar` necesita **al menos un `capturar`**: `finalmente` no basta por
sí solo. Si lo que quieres es que algo se haga pase lo que pase sin tratar el
error, captura y relanza:

```lince
intentar { arriesgado() }
capturar (error e) { lanzar e }
finalmente { cerrar() }
```

### Tipos de error predefinidos

| Tipo | Cuándo |
|------|--------|
| `Error` | error genérico |
| `ErrorTipo` | tipo de dato incorrecto |
| `ErrorRango` | índice o valor fuera de rango |
| `ErrorNulo` | valor nulo inesperado |
| `ErrorMatematico` | división por cero, etc. |
| `ErrorArgumento` | argumentos incorrectos |
| `ErrorRecursion` | recursión demasiado profunda |
| `ErrorJuego` | fallo del módulo `juego` (sin SDL2, sin pantalla…) |

### Todos los errores se pueden capturar

Lo que el lenguaje detecta por su cuenta llega igual que un `lanzar`: un método
con los argumentos mal, un índice fuera de rango, un campo o método que no
existe, llamar a algo que no es una función, asignar a una constante… Cada uno
trae su tipo (`ErrorArgumento`, `ErrorRango`, `Error`…) y se captura con
`intentar/capturar`. Ninguno cierra el programa por su cuenta.

Un error que nadie captura termina el programa y dice **la línea**:

```
❌ ErrorArgumento en línea 5: 'agregar' necesita exactamente 1 argumento.
```

En el REPL el error se muestra y la sesión sigue. Si hay varios errores en
cadena, se informa del primero, que es la causa, y no de los que vienen detrás
como consecuencia suya.

El objeto error tiene: `e.mensaje`, `e.tipo`, `e.linea` y `e.archivo` (el fichero donde
pasó: el de una función importada, aunque se llame desde otro). Un error sin capturar acaba el
programa con `❌ ErrorTipo en línea 3: ...`, y si pasó en un fichero importado, con
`❌ ErrorTipo en línea 3 de ./libs/enemigos.lince: ...` (también los errores de sintaxis). Lo que
escribe `escribir` sale en el momento, en orden con los errores, aunque la salida no sea una
terminal (un editor, un IDE, un archivo).

---

## Módulos estándar

```lince
importar "matematica"
importar "texto"
importar "archivos"
importar "tiempo"
importar "sistema"
importar "json"
importar "pruebas"
importar "juego"
importar "anuncios"     # anuncios recompensados (Android)
importar "compras"      # compras en Google Play (Android)
importar "red"          # partidas en red
importar "historia"     # novelas visuales e historias con decisiones
importar "steam"        # logros, estadísticas y marcadores (Steam, y también sin él)
```

### `matematica`

```lince
matematica.abs(-5)            # 5
matematica.piso(3.9)          # 3
matematica.techo(3.1)         # 4
matematica.redondear(3.5)     # 4
matematica.truncar(3.9)       # 3
matematica.es_entero(4.0)     # verdadero
matematica.raiz(25)           # 5
matematica.potencia(2, 8)     # 256
matematica.log2(8)            # 3
matematica.log10(1000)        # 3
matematica.logaritmo(1)       # 0
matematica.seno(0)            # 0
matematica.coseno(0)          # 1
matematica.tangente(0)        # 0
matematica.maximo(3, 7)       # 7
matematica.minimo(3, 7)       # 3
matematica.factorial(5)       # 120
matematica.combinaciones(5,2) # 10
matematica.aleatorio()        # 0.0 .. 1.0
matematica.aleatorio(1, 10)   # entero entre 1 y 10
matematica.grados(matematica.PI)  # 180 (juego mide los ángulos en grados)
matematica.radianes(90)       # 1.5707... (seno y coseno van en radianes)
matematica.PI                 # 3.14159...
matematica.E                  # 2.71828...
matematica.TAU                # 6.28318...
```

### `texto`

```lince
texto.unir(["a","b"], "-")    # "a-b"
texto.formato("{} de {}", [1, 3])   # "1 de 3": cada {} por un valor
texto.decimales(3.5, 2)       # "3.50": siempre con esos decimales (de 0 a 20), redondeando
texto.miles(1234567)          # "1.234.567"; con decimales, "1.234,5", como en español
texto.miles(1234567, ",")     # "1,234,567"; con otro separador, los decimales tras un punto
```

El módulo se queda con lo que no parte de un texto. Lo que sí (dividir, buscar, extraer...) son
métodos del texto (ver **Texto — métodos**).

### `archivos`

```lince
archivos.leer("datos.txt")
archivos.escribir("out.txt", "contenido")
archivos.agregar("log.txt", "línea")
archivos.existe("archivo.txt")
archivos.eliminar("archivo.txt")
archivos.copiar("a.txt", "b.txt")
archivos.mover("viejo.txt", "nuevo.txt")
archivos.es_directorio("carpeta")
archivos.crear_directorio("carpeta")
archivos.listar("carpeta")        # lista de nombres
```

En un juego hecho con `lince compilar` o `lince repartir`, `leer`, `existe` y `listar` también
encuentran los archivos que lleva dentro (si no hay uno con ese nombre en el disco).

### `tiempo`

```lince
tiempo.ahora()     # segundos desde 1970, con decimales (sirve para medir tiempos)
tiempo.fecha()     # "2025-01-15"
tiempo.hora()      # "14:30:00"
tiempo.esperar(0.5) # para el programa medio segundo (en un juego, mejor una tarea con esperar())
```

### `sistema`

```lince
sistema.ejecutar("ls -la")             # devuelve lo que escribe el comando
sistema.proceso("make")                # {"salida", "error", "codigo", "ok"}
sistema.existe("archivo.txt")
sistema.ejecutable()                   # la ruta del propio lince (para lanzar otro programa con él)
sistema.entorno("CLAVE")               # una variable de entorno (nulo si no está)
sistema.establecer_entorno("CLAVE", "valor")   # con nulo, la quita
sistema.conexion()                     # "con_conexion", "sin_conexion" o "desconocida"
sistema.conexion_medida()              # verdadero con datos móviles (de pago por uso), nulo si no se sabe
sistema.salir(0)
```

`sistema.conexion()` dice si el aparato tiene Internet ahora mismo, sin abrir
ninguna conexión y enseguida (lo mira como mucho una vez por segundo): en
Linux, si hay una ruta por defecto por una interfaz encendida; en Windows, lo
que dice el sistema (`INetworkListManager`); en Android, la red activa con
Internet comprobado (un wifi con portal cautivo es `"sin_conexion"`). Si el
sistema no deja saberlo, `"desconocida"`, nunca un error. En Android necesita
el permiso `ACCESS_NETWORK_STATE`, que `lince repartir --android` / `--aab`
pone solo en los juegos que llaman a `conexion()` o `conexion_medida()`.
`conexion_medida()` solo se sabe en Android (en el ordenador, `nulo`). En las
pruebas, `LINCE_CONEXION=con`, `sin`, `medida` (con conexión de pago por uso)
o `desconocida` la fija, y `juego.jugar()` tiene la opción `"conexion"`.

### `anuncios` (Android)

Anuncios **recompensados**: el jugador decide ver uno para conseguir algo (una vida, una pista,
seguir la partida). Solo ese formato, y solo cuando el juego llama a `mostrar()`: Lince no enseña
ningún anuncio por su cuenta (ni al abrir, ni al volver a la app, ni a ratos).

```lince
importar "anuncios"

anuncios.configurar({"app": "ca-app-pub-...~...", "bloque": "ca-app-pub-.../...", "pruebas": verdadero})
anuncios.pedir_consentimiento()     # el formulario de Google (UMP), donde haga falta
anuncios.preparar()                 # empieza a cargar uno, sin enseñar nada
anuncios.estado()                   # "sin_preparar", "cargando", "listo", "sin_conexion", "error",
                                    # "falta_consentimiento" o "no_disponible"
anuncios.mostrar()                  # solo con estado() "listo"; si no, ErrorJuego
anuncios.resultado()                # nulo mientras no acaba; luego, una sola vez:
                                    # {"recompensa", "motivo", "tipo", "cantidad"}
anuncios.consentimiento()           # "no_hace_falta", "concedido", "denegado" o "pendiente"
anuncios.personalizados()           # ¿pueden ser personalizados? (concedido o no hace falta)
```

- `configurar` va antes que lo demás (si no, `ErrorJuego`). `"app"` y `"bloque"` son los
  identificadores de AdMob; con `"pruebas"` (verdadero si no se dice) salen los anuncios de prueba
  de Google, que se pueden tocar sin miedo; con `"pruebas": falso`, los de verdad. `"espera"` son
  los segundos que puede tardar en cargar (10): después, `"error"` o `"sin_conexion"`, nunca una
  espera sin fin. Un anuncio cargado caduca a la hora; `preparar()` trae otro.
- `resultado()["motivo"]` es `"completado"`, `"cerrado"` (lo cerró antes de acabar), `"error"` o
  `"sin_conexion"`. Solo hay `"recompensa"` si Google confirma que se vio entero; `"tipo"` y
  `"cantidad"` son los de la recompensa puesta en AdMob. Mientras se ve el anuncio el juego queda en
  pausa, como al salir de la app. Si el juego se cierra antes, el resultado se pierde.
- Sin consentimiento (en Europa), `estado()` es `"falta_consentimiento"` hasta que el jugador
  responde al formulario de `pedir_consentimiento()` (mientras el formulario está abierto,
  `estado()` sigue así y `consentimiento()` es `"pendiente"`: no hay que dar el anuncio por fallido
  por tardar; después, `preparar()` otra vez). Con `"denegado"` los anuncios no son
  personalizados.
- `lince repartir --android` / `--aab` mete la biblioteca de anuncios de Google, los permisos
  `INTERNET`, `ACCESS_NETWORK_STATE` y `AD_ID` y el identificador de la app de AdMob (el que está en
  el código, o `--anuncios-app`) **solo** en los juegos que importan `anuncios`.
- En el ordenador no hay anuncios (`estado()` es `"no_disponible"`). `LINCE_ANUNCIOS=completar`,
  `cerrar`, `fallar`, `sin_conexion` o `no_disponible` los simula: `mostrar()` enseña un segundo
  de «anuncio de prueba» y `resultado()` da ese final; `LINCE_ANUNCIOS_CONSENTIMIENTO` simula el
  consentimiento. `juego.jugar()` tiene la opción `"anuncios"`.

### `compras` (Android)

Productos que se compran **una vez y son para siempre** (no consumibles), con Google Play Billing:
la versión completa, un paquete de aspectos, quitar anuncios. Ni consumibles ni suscripciones.

```lince
importar "compras"

compras.estado()                    # "lista", "conectando", "sin_conexion" o "no_disponible"
compras.consultar_productos(["version_completa"])
compras.productos()                 # nulo mientras no llegan; luego [{"id", "titulo", "descripcion", "precio"}]
compras.comprar("version_completa") # abre la compra de Google Play
compras.resultado_compra()          # nulo mientras no acaba; luego, una vez: {"id", "resultado", "mensaje"}
compras.restaurar()                 # pregunta a Google Play lo que tiene el jugador
compras.comprados()                 # nulo mientras no llega; luego {"ok", "productos": [ids]}
```

- Todo es asíncrono: se pide y la respuesta llega unos fotogramas después.
- `"resultado"` es `"comprado"`, `"ya_comprado"`, `"cancelado"`, `"pendiente"` (se pagará más tarde:
  cuando se complete, sale en `comprados()`), `"error"`, `"sin_conexion"` o `"no_disponible"`.
  Lince confirma cada compra a Google (*acknowledge*) y no da `"comprado"` hasta que la
  confirmación termina (si no, Google la devuelve a los tres días).
- `comprados()` da solo lo que está en vigor (no lo devuelto). Lince no guarda nada: el juego
  decide qué recordar para jugar sin conexión. `comprar()` con otra compra en curso, `ErrorJuego`.
- La biblioteca de Google Play Billing y los permisos `BILLING` e `INTERNET` van **solo** en los
  juegos que importan `compras`.
- En el ordenador no hay tienda (`estado()` es `"no_disponible"`). `LINCE_COMPRAS` la simula:
  `"comprar=comprado;tiene=id_1;precio=3,99 €"`, con `comprar=` el resultado de las compras
  (`comprado`, `ya_comprado`, `cancelado`, `pendiente`, `error`, `sin_conexion`), `tiene=` lo que ya
  tiene el jugador, `productos=` los que existen (si no, todos) y `precio=`; o `sin_conexion` o
  `no_disponible`. `juego.jugar()` tiene la opción `"compras"`.

### `steam`

Logros, estadísticas y marcadores. Con Steam van a Steam; donde no lo hay (itch.io, la web, Android o
mientras se hace el juego) se guardan en el aparato, así que **el mismo código vale en todas partes**. Si
luego se juega con Steam, los logros que ya se tenían se le pasan.

```lince
importar "steam"

steam.lograr("PRIMER_FINAL")                  # verdadero solo la primera vez
steam.progreso("TODOS_LOS_LIBROS", 3, 10)     # «3 de 10»; al llegar a 10, lo da
steam.sumar("saltos")                         # una estadística: suma 1
steam.enviar_puntos("mejores", 1200)
steam.pedir_mejores("mejores", {"de": "amigos", "cuantos": 5})
sea tabla = steam.mejores()                   # nulo mientras no llega; luego [{"puesto", "nombre", "puntos", "yo"}]
```

| Función | Qué hace |
|---|---|
| `disponible()` · `porque()` | ¿está Steam en marcha con este juego? · si no, qué falta |
| `nombre()` · `idioma()` | cómo se llama el jugador en Steam · el idioma que eligió allí (`"spanish"`); `nulo` sin Steam |
| `lograr(id)` | da un logro; verdadero si es nuevo. Se puede llamar en cada fotograma. Steam enseña su aviso; sin Steam, lo enseña el juego si quiere |
| `logrado(id)` · `logros()` · `olvidar_logros()` | ¿lo tiene? · los que tiene · los quita, para probar |
| `progreso(id, va, de)` | enseña el avance de un logro, y lo da al llegar |
| `estadistica(nombre[, valor])` · `sumar(nombre[, cuanto])` | la lee o la cambia · le suma (1 si no se dice) |
| `enviar_puntos(marcador, puntos[, opciones])` · `enviado()` | los manda (un número entero; con `"menor_gana": verdadero`, gana el más pequeño) · `nulo` mientras no acaba; luego `{"puntos", "mejora", "puesto"}` o `{"error"}` |
| `pedir_mejores(marcador[, opciones])` · `mejores()` | pide la tabla: `"de"` `"mundo"`, `"amigos"` o `"cerca"`, y `"cuantos"` · la tabla, `nulo` mientras no llega y `[]` si no se pudo. Sin Steam, las diez mejores de este aparato |
| `abrir([que])` | la ventana de Steam encima del juego (`"achievements"`, `"friends"`...) |

- Los nombres de los logros, las estadísticas y los marcadores son los que se pongan en Steamworks. Los
  marcadores se crean solos.
- **La biblioteca de Steamworks no va con Lince**: cada uno la descarga con su cuenta de desarrollador, y
  `lince repartir --steam` la pone junto al juego (ver «Steam», más abajo). Para probar antes de subirlo: la
  biblioteca y un archivo `steam_appid.txt` con el número del juego, junto al `.lince`, y Steam abierto.
- **Las partidas en la nube no necesitan código**: se activan en la web de Steam, y `lince repartir --steam`
  dice qué poner.

### `red`

Partidas en red para 2 a 16 jugadores: uno la crea y los demás se unen. Nada espera: en cada
fotograma se recoge lo que haya llegado.

```lince
importar "red"
red.crear(45454, {"nombre": "Ana", "juego": "carreras 1"})                  # uno
red.unirse("192.168.1.20", 45454, {"nombre": "Luis", "juego": "carreras 1"})  # los demás

# en cada fotograma:
sea s = red.recibir()
mientras s != nulo {
    si s["tipo"] == "mensaje" { mover_a(s["de"], s["datos"]) }
    s = red.recibir()
}
red.enviar({"x": x, "y": y})
```

| Función | Qué hace |
|---|---|
| `crear(puerto[, opciones])` | crea la partida; quien la crea es el jugador 1. Opciones: `maximo` (4; de 2 a 16), `nombre` (del jugador), `sala` (el nombre de la partida), `juego` (solo entran los que pongan el mismo: conviene que lleve la versión) y `visible` (verdadero: sale en `buscar`) |
| `unirse(direccion, puerto[, opciones])` | empieza a conectarse; `estado()` y `recibir()` dicen cómo va. Opciones: `nombre` y `juego` |
| `buscar(puerto[, opciones])` | las partidas de la red de casa: `[{"direccion", "sala", "jugadores", "maximo"}]`. Se llama en cada fotograma: pregunta de vez en cuando y va dando las que contestan. Opción: `juego` |
| `estado()` · `motivo()` | `"desconectado"`, `"conectando"`, `"conectado"` o `"anfitrion"` (quien la creó) · por qué se cortó |
| `yo()` · `jugadores()` | mi número (`nulo` si no estoy en una partida) · `[{"id", "nombre"}]` |
| `enviar(datos[, a])` | manda algo a todos los demás, o solo al jugador `a`. Puede ser lo mismo que admite el JSON: números, textos, lógicos, `nulo`, listas y diccionarios (con las claves de texto) |
| `recibir()` | lo siguiente que ha llegado, o `nulo`: un diccionario con `"tipo"` `"mensaje"` (`de`, `datos`), `"entra"` o `"sale"` (`de`, `nombre`), `"conectado"` o `"fin"` (`motivo`) |
| `expulsar(id)` · `cerrar()` | echa a un jugador (solo quien creó la partida) · se va; si la creó él, se acaba para todos |
| `direccion()` | la dirección de este aparato en su red, para decírsela a los demás |

**Cómo repartir el juego.** Lo más sencillo, y lo que evita trampas: los demás solo mandan qué
teclas pulsan, y quien creó la partida mueve a todos y les dice cómo está todo unas 20 veces por
segundo. Así va `examples/16_en_red.lince`. Lo que llega de otro jugador lo ha podido escribir
cualquiera: comprueba que es lo que esperas antes de usarlo.

**Lo que no hace.** No hay un servidor de Lince que junte a la gente: en la misma wifi funciona sin
más, pero por internet quien crea la partida tiene que abrir su puerto en el router (o usar una red
privada como Tailscale). **Nada va cifrado**: no mandes contraseñas. Es TCP e IPv4: llega todo y en
orden, y si la conexión se atasca llega tarde; para un juego de reflejos por internet se nota. Un
mensaje ocupa 64 KB como mucho, y a quien no dice nada en 20 segundos se le da por perdido. Con un
nombre en vez de una dirección, `unirse` puede parar el juego un momento mientras lo busca.

Un `.apk` o `.aab` lleva el permiso `INTERNET` solo si el juego importa `red` (o anuncios o compras).

### `historia`

Novelas visuales e historias con decisiones. La historia se escribe aparte, en un archivo de texto
`.historia` que se lee como un guion de teatro, y el módulo pone lo demás: portada, guardar y cargar,
volver atrás, historial, avance automático, saltar lo ya leído, galería, finales y opciones.

```lince
importar "juego"
importar "historia"

juego.abrir("El faro", 1280, 720)
historia.cargar("faro.historia", {"fuente": "arte/letra.ttf"})
mientras juego.abierto() {
    historia.jugar()
    juego.presentar()
}
```

```
@titulo El faro
@personaje lia "Lía" #ff9ac0

== llegada
@fondo playa fundido 1
Amanece. El mar está tan quieto que parece de cristal.
@entra lia alegre izquierda
lia: ¡Buenos días! ¿Has dormido [color]algo[/color]?
@pon amistad = 0
* Como un tronco
    lia triste: Qué envidia.
* Nada. ¿Desayunamos?
    @pon amistad + 1
* Me voy -> puerto
@si amistad > 0
    lia alegre: ¡Claro!
@final "Con churros"

== puerto
Aquí no hay nadie.
```

**El guion.** Una línea, una cosa. Las escenas se siguen una a otra si nada dice lo contrario.

| Línea | Qué hace |
|---|---|
| `Amanece.` · `: Nota: no hay nadie.` | lo cuenta el narrador; con `:` delante aunque dentro haya dos puntos |
| `lia: Hola.` · `lia triste: Hola.` | lo dice un personaje; con un gesto, además cambia de cara |
| `== puerto` | empieza una escena |
| `-> puerto` · `-> fin` | salta a esa escena · acaba la historia |
| `* Me voy` · `* Me voy [si dinero > 3] -> puerto` | una respuesta. Debajo, con sangría, lo que pasa al elegirla. Con `[si ...]`, solo sale si se cumple |
| `# ...` | un comentario |
| `@titulo` · `@autor` · `@carpeta dibujos` | al principio: el título, quién la ha hecho y otra carpeta donde buscar |
| `@personaje lia "Lía" #ff9ac0` | quién es: cómo se escribe en el guion, cómo sale en pantalla y su color |
| `@fondo playa` · `@fondo #203050` | cambia el fondo por una imagen o un color. Detrás, `fundido 2` (segundos) o `corte` |
| `@ilustracion ola` · `@ilustracion nada` | una imagen a toda pantalla, que se queda en la galería · la quita |
| `@entra lia alegre izquierda` · `@mueve lia 30` · `@gesto lia triste` · `@sale lia` · `@sale todos` | los personajes. El sitio es `izquierda`, `centro`, `derecha` o de 0 a 100; sin él se reparten |
| `@musica olas` · `@sonido puerta` · `@voz lia_01` | suenan; `volumen 0.5` detrás. `@musica nada` la calla |
| `@video intro` | un vídeo `.mpg` a toda pantalla, con su sonido (`volumen 0.5` detrás). Al acabar sigue sola; espacio, clic o Esc se lo saltan |
| `@espera 1.5` · `@temblor` · `@temblor 12` | para un momento · sacude la pantalla |
| `@pon amistad = 2` · `@pon amistad + 1` · `@pon llave` | apunta un valor · suma (o resta) · dice que sí |
| `@si ...` · `@sino si ...` · `@sino` | lo que va debajo con sangría, solo si se cumple |
| `@pregunta nombre ¿Cómo te llamas?` | quien juega escribe algo, y queda en `nombre` |
| `@evento dados 2` | deja paso al código del juego (abajo) |
| `@final "Con churros"` | acaba y apunta ese final |

En las cuentas valen `+ - * /`, `= != < > <= >=`, `y`, `o`, `no`, `sí`, paréntesis, números y textos entre
comillas. Lo que no se ha apuntado nunca vale 0. Dentro de lo que se dice: `{nombre}` o `{dinero * 2}`
pone su valor, `[pausa 0.5]` se calla un momento, `[color #ff0000]así[/color]`, `[lento]así[/lento]` y
`[tiembla]así[/tiembla]`.

**Dibujos y sonidos.** Van por su nombre, sin carpeta ni extensión. Se buscan junto al guion y en `arte`,
`imagenes`, `sonidos`, `musica`, `voces` y `recursos`. El de un personaje es `lia_alegre.png` (o
`lia/alegre.png`), y si no hay, `lia.png`. **Lo que falta no para la historia**: el fondo sale con su
nombre y el personaje es una silueta, así que se puede escribir entera antes de dibujar nada.
Un fondo también puede ser un vídeo `.mpg`: se repite, sin sonido.

| Función | Qué hace |
|---|---|
| `cargar(ruta[, opciones])` | lee la historia y la deja en la portada. Opciones, abajo |
| `jugar()` | en cada fotograma: la mueve y la dibuja |
| `empezar([escena])` | desde el principio, o desde esa escena |
| `evento()` · `datos()` · `seguir([valor])` | el `@evento` que espera al juego, o `nulo` · lo que lleva detrás · continúa la historia, con `valor` en `resultado` |
| `valor(nombre)` · `poner(nombre, valor)` | lee y cambia lo que apunta la historia |
| `escena()` · `terminada()` · `final()` | en cuál va · si ha acabado · qué final ha salido |
| `volver()` · `guardar(hueco)` · `recuperar(hueco)` | una frase atrás · guarda y carga en ese hueco. Devuelven `falso` si no se puede (`guardar` no devuelve nada) |
| `revisar(ruta)` | los problemas del guion: `[{"tipo", "linea", "mensaje"}]` |
| `resumen(ruta)` | qué hay en él: `titulo`, `autor`, `palabras`, `personajes`, `escenas` (con `va`, a cuáles lleva), `finales`, `ilustraciones`, `nombres` y `problemas` |

Opciones de `cargar`: `fuente` y `letra` (un `.ttf` y su tamaño), `color`, `caja` y `acento` (colores),
`lineas` (las que caben en la caja), `velocidad` (letras por segundo), `alto_personajes` (de 0 a 1),
`personajes_apagados` (`falso`: quien no habla no se oscurece), `portada` (una imagen), `barra` (`falso`: sin
los botones de debajo), `menu` (`falso`: sin portada ni menús, para meter una historia en otro juego) y
`guardado` (el nombre de sus partidas; conviene si hay más de una historia).

**Idiomas.** Todo lo que se dice pasa por `juego.traducir`, así que basta con un `idiomas/en.txt` con las
frases del guion tal cual y su traducción.

**Un minijuego en medio.** La historia se para en `@evento` y el código toma el mando:

```lince
historia.jugar()
si historia.evento() == "dados" {
    juego.texto("Pulsa D para tirar", 40, 40)
    si juego.tecla_pulsada("d") { historia.seguir(matematica.aleatorio(1, 6)) }
}
```

**Teclas.** Seguir: espacio, Intro, clic, dedo o A. Volver: rueda arriba, RePág o LB. Menú: Esc, botón
derecho o B. H, el historial; A, automático; S o RB, saltar lo leído (o Ctrl, mientras se pulsa); Tab o X,
quitar la caja para ver el dibujo. Todo lo leído se recuerda de una partida a otra.

`lince comprobar faro.historia` dice lo que está mal (una escena que no existe, un `@si` a medias) y lo que
falta (dibujos, sonidos, escenas a las que no se llega). También lo mira al comprobar el juego que la
carga. Y al compilarlo o repartirlo, el guion va dentro con los dibujos y sonidos que nombra. Para probar
una escena sin pasar por las anteriores: `LINCE_HISTORIA_ESCENA=puerto lince juego.lince`; y desde una línea
del guion, con el fondo y los personajes que tocan ahí, `LINCE_HISTORIA_LINEA=23`.

### `json`

```lince
sea datos = json.parsear("\{\"nombre\": \"Ana\"}")   # \{: la llave tal cual
escribir(datos["nombre"])
escribir(json.texto({"clave": "valor"}))
escribir(json.texto({"clave": [1, 2]}, verdadero))   # en varias líneas, con sangría
```

`json.parsear` da un error si el texto no es JSON válido. Los números se escriben con las cifras
justas para leerlos después iguales.

Lo normal es leer el JSON de un archivo (`json.parsear(archivos.leer("datos.json"))`);
escrito dentro de un texto, cada `{` lleva delante `\` para que no se tome por
un valor metido en el texto (ver «Texto con valores dentro»).

### Fechas (`tiempo`)

```lince
importar "tiempo"
sea t = tiempo.crear_utc(2024, 2, 29, 13, 5, 9)         # marca de tiempo (segundos desde 1970)
tiempo.formatear_utc(t, "%d/%m/%Y %H:%M")                # "29/02/2024 13:05"
tiempo.partes_utc(t)                                     # {"anio":..., "mes":..., "dia":..., "hora":..., "minuto":..., "segundo":..., "dia_semana":..., "dia_anio":...}
tiempo.analizar_utc("2024-02-29", "%Y-%m-%d")            # marca de tiempo, o nulo si no encaja
```

`crear`, `formatear`, `partes` y `analizar` usan la hora local; las versiones
`_utc` no dependen de la zona horaria. `dia_semana` va de 0 (domingo) a 6. Los
formatos son los de `strftime`; `analizar` entiende `%Y %y %m %d %H %M %S`.

### `juego`

Ventana 2D con dibujo, imágenes, teclado, ratón, mando y sonido, para hacer
videojuegos. Usa SDL2, que se carga al abrir la ventana (no hace falta para compilar
Lince). Las imágenes y el OGG los lee el propio Lince. En Debian/Ubuntu:
`sudo apt install libsdl2-2.0-0`; en Windows, `SDL2.dll` junto al juego (`lince repartir`
la pone).

Casi todo `juego` está en C, porque habla con la pantalla, el teclado, el mando y el altavoz o
trabaja píxel a píxel. Lo que no lo necesita está escrito en Lince, en
[`src/lince/juego.lince`](src/lince/juego.lince), y va dentro del ejecutable: `combo`,
`mantenida`, `pulsaciones`, `curva`, `suavizar`, `acercar`, las escenas y el animador (`animador`,
`animacion`, `acabada`, `pisada`, `golpe` y `libre`; `dibujar()` y `caja()` le preguntan qué
cuadro toca). Para quien lo usa no hay
diferencia; quien quiera una versión distinta puede leerla y copiarla. Un error dentro de una de
esas funciones se cuenta en la línea del programa que la llamó.

Reglas de todo el módulo:

- **Los tiempos, en segundos** (`0.5` es medio segundo), y los ángulos en grados.
- **Las opciones van en un diccionario**, y una opción mal escrita es un error que dice cuáles
  hay: `dibujar(): no conozco la opción 'escla' (hay "escala", "ancho"...)`.
- **Los errores:** `ErrorTipo` si un argumento no es del tipo que toca, `ErrorArgumento` si su
  valor (o una opción) no vale, y `ErrorJuego` si falla algo de fuera: la ventana sin abrir,
  un archivo que no está o no se puede escribir, sin SDL2... `capturar (error e)` los
  captura todos.

El bucle lo escribes tú:

```lince
importar "juego"
juego.abrir("Mi juego", 800, 600)
sea x = 100
mientras juego.abierto() {
    si juego.tecla("derecha") { x = x + 300 * juego.dt() }     # dt: segundos del último fotograma
    juego.limpiar([20, 20, 30])
    juego.circulo(x, 300, 20, "#ffc850")
    juego.texto("Hola", 10, 10, {"escala": 3})
    juego.presentar()                                          # muestra, espera a 60 fps y lee la entrada
}
```

**Ventana y bucle**

| Función | Qué hace |
|---|---|
| `abrir(título, ancho, alto[, {"escala": n}])` / `cerrar()` / `salir()` | abre la ventana / la destruye / pide terminar el bucle (`abierto()` pasa a falso, como al pulsar la X). Con `escala`, la ventana es `n` veces mayor y cada píxel del juego se ve como un cuadrado de n × n: `abrir("Pelea", 320, 180, {"escala": 3})` para un juego de píxeles grandes, como los de consola portátil (con `"escala_entera": verdadero`, al agrandarse solo por 2, 3, 4...: el pixel art sin píxeles de dos tamaños, con bandas negras si hace falta); todo se sigue midiendo en 320 × 180 |
| `abierto()` · `titulo(t)` · `ancho()` · `alto()` | estado y tamaño |
| `presentar()` | hace avanzar las [tareas](#tareas), muestra lo dibujado, espera al siguiente fotograma y actualiza la entrada y `dt()` |
| `dt()` · `fps()` · `tiempo()` | segundos del último fotograma · fotogramas por segundo · segundos desde que se abrió. Son tiempo de juego: se paran con `congelar()` y van más despacio con `velocidad()` (ver **Peleas**) |
| `tiempo_real()` | segundos desde que se abrió, sin pararse con `congelar()` ni cambiar con `velocidad()`: para lo que tiene que seguir moviéndose durante un parón (un menú, el fundido de las escenas) |
| `pantalla_completa([sí/no])` | sin argumento alterna; el juego se escala sin deformarse y el ratón sigue en coordenadas del juego |

**Dibujo**

| Función | Qué hace |
|---|---|
| `limpiar([color])` | rellena toda la ventana |
| `cubrir(color)` | pinta toda la ventana encima de lo dibujado, sin moverse con la cámara ni con el temblor: con alfa la oscurece o la tiñe (`juego.cubrir([0, 0, 0, 160])` en una pausa) |
| `rectangulo(x, y, ancho, alto[, color])` · `contorno(...)` | rectángulo relleno / solo borde |
| `circulo(x, y, radio[, color])` · `linea(x1, y1, x2, y2[, color])` | |
| `poligono(puntos[, color[, opciones]])` | rellena el polígono de esos puntos `[[x, y], [x, y], ...]` (también con entrantes). Opciones: `relleno` (falso: solo el borde) y `capa` |
| `texto(t, x, y[, opciones])` · `ancho_texto(t[, escala])` | fuente de mapa de bits incluida (mayúsculas, cifras, signos; las minúsculas salen como mayúsculas; tildes y ñ se marcan) |
| `texto(t, x, y, opciones)` · `ancho_texto(t, opciones)` · `medir_texto(t[, opciones])` | con otra fuente, alineado o partido en líneas (ver **Letras**, abajo). `medir_texto` da `[ancho, alto]` |
| `camara(x, y[, opciones])` · `camara()` | desplaza todo lo que se dibuja (para mundos más grandes que la pantalla) / vuelve a (0, 0), por ejemplo para el marcador, que tampoco tiembla con `temblor()`. Opciones: `zoom` (2: todo el doble de grande; 0,5: se ve el doble de mundo), `angulo` (grados, como en `dibujar`) y `zona` (`[x, y, ancho, alto]`: la parte de la pantalla donde se ve, para la pantalla partida); ver **Cámara**, abajo |
| `camara_actual()` · `camara(guardada)` | `{"x", "y", "zoom", "angulo", "zona", "temblor"}` de la cámara de ahora, y volver a ella |
| `a_mundo(x, y)` · `a_pantalla(x, y)` | el punto del mundo que se ve en (x, y) de la pantalla, y al revés, con la cámara de ahora (zoom, giro y zona incluidos): `juego.a_mundo(juego.raton())` es dónde hace clic el jugador. Están escritas en Lince |
| `capa(n)` · `capa()` | lo que se dibuje desde ahora va en la capa `n` (ver **Capas**, abajo) / vuelve a la 0; devuelve la de antes |
| `captura(ruta)` | guarda la ventana como `.bmp` |

**Cámara.** `(x, y)` es la esquina de arriba a la izquierda de lo que se ve, como siempre: el zoom
y el giro van alrededor del centro, así que una cámara que ya seguía al jugador lo sigue igual
con zoom. Con `zona`, lo que se dibuja con esa cámara se ve solo en esa parte de la pantalla; dos
cámaras, una para cada jugador, hacen la pantalla partida:

```lince
juego.camara(j1["x"] - 200, j1["y"] - 300, {"zona": [0, 0, 400, 600]})
dibujar_mundo()
juego.camara(j2["x"] - 200, j2["y"] - 300, {"zona": [400, 0, 400, 600], "zoom": 1.5})
dibujar_mundo()
juego.camara()                    # el marcador, encima de las dos
```

**Capas.** Lo que se dibuja con la opción `"capa"` (en `dibujar` y `texto`) o después de
`juego.capa(n)` (para lo demás: rectángulos, mapas, partículas...) no sale aún: `presentar()` lo
dibuja todo ordenado, lo de las capas más altas encima, y en la misma capa en el orden en que se
pidió. Sin capa es la 0. Así se puede dibujar en cualquier orden: por ejemplo, cada personaje con
`"capa": y` sale delante de los que están más arriba en la pantalla. Lo que se dibuja antes de la
primera capa queda debajo de todo (el fondo); lo que va después, sin capa, entra en el orden como
capa 0, así que el marcador lleva una capa alta (`juego.capa(1000)`). Cada cosa se dibuja con la
cámara que tenía al pedirla.

```lince
juego.dibujar(fondo, 0, 0)                                    # antes de las capas: debajo
para cada diccionario p en personajes {
    juego.dibujar(p["imagen"], p["x"], p["y"], {"capa": p["y"]})   # los de abajo, delante
}
juego.capa(1000)
juego.texto("Vidas: {vidas}", 10, 10)                         # el marcador, encima de todo
juego.capa()
```

**Luces.** Para la noche, una cueva o una casa a oscuras: `luz(x, y, radio[, opciones])` pone una
luz en el mundo y `dibujar_luces(ambiente)` oscurece lo dibujado hasta el color `ambiente` salvo
donde hay luz (las de colores se suman). Las luces respetan la cámara (también el zoom, el giro y
la pantalla partida) y valen para ese fotograma: en cada uno se ponen otra vez, así una antorcha
que parpadea es una luz con el radio cambiando. `dibujar_luces` va después del mundo y antes del
marcador, que así no se oscurece, o con `"capa"` (como `cubrir`).

```lince
juego.luz(antorcha["x"], antorcha["y"], 110, {"color": [255, 170, 80]})
juego.luz(yo["x"], yo["y"], 250, {"forma": "cono", "angulo": mira, "apertura": 50})   # una linterna
juego.dibujar_luces([25, 25, 50])                                                     # la noche
juego.camara()
juego.texto("Vidas: {vidas}", 10, 10)                                                 # sin oscurecer
```

| Función | Qué hace |
|---|---|
| `luz(x, y, radio[, opciones])` | una luz en ese punto del mundo, para este fotograma. Opciones: `color` ([255, 255, 255]), `intensidad` (0 a 1), `forma` (`"circulo"` o `"cono"`), `angulo` (hacia dónde apunta el cono, en grados) y `apertura` (lo ancho del cono, 60), `muros` (lo que no atraviesa, ver abajo) y `borde` (los píxeles de la pared que se iluminan, 8) |
| `dibujar_luces(ambiente[, opciones])` | oscurece todo lo dibujado hasta el color `ambiente` (`[0, 0, 0]` es negro del todo) salvo donde hay luces, y las olvida. Opción: `capa` |

**Sombras.** Con `"muros"`, la luz se para en las paredes. Vale un mapa (`mapa.crear` o `mapa.tiled`;
no los isométricos) o una lista de muros, que pueden ser `[x, y, ancho, alto]`, una lista de puntos
`[[x, y], ...]` (con dos puntos, una pared fina), un diccionario con `x`, `y`, `ancho` y `alto` (un
cuerpo de la física, una puerta) o también un mapa. Cada luz lleva los suyos, así que una puerta que
se abre es un muro que deja de estar en la lista.

```lince
juego.luz(yo["x"], yo["y"], 250, {"muros": MAPA})
juego.luz(farol["x"], farol["y"], 200, {"muros": [MAPA, puerta, [[300, 80], [340, 120], [300, 120]]]})
```

**Filtros.** Cambian lo que ya está dibujado en la pantalla: se llaman después del mundo y antes del
marcador, y se pueden poner varios. `x` e `y` son un punto del mundo (respetan la cámara); todos
admiten `zona` (`[x, y, ancho, alto]` en la pantalla: lo de fuera no cambia) y `capa`.

```lince
juego.filtro("onda_expansiva", {"x": bomba["x"], "y": bomba["y"], "radio": pasado * 400})
si bajo_el_agua { juego.filtro("ondas") }
```

| Filtro | Qué hace, y sus opciones |
|---|---|
| `"ondas"` | la imagen ondula: el agua, el calor. `fuerza` (4 píxeles), `longitud` (de una ola, 40), `velocidad` (1) y `direccion` (`"horizontal"` o `"vertical"`) |
| `"onda_expansiva"` | un anillo que empuja la imagen; se hace crecer su `radio`. `x`, `y`, `radio`, `ancho` y `fuerza` |
| `"lente"` | aumenta (o encoge, con `fuerza` negativa) alrededor de `x`, `y`. `radio` y `fuerza` |
| `"remolino"` | retuerce alrededor de `x`, `y`. `radio` y `fuerza` (los grados en el centro) |
| `"pixelar"` · `"desenfocar"` | cuadros de `tamaño` píxeles · borroso, con su `fuerza` |
| `"brillo"` | lo claro deslumbra. `fuerza` |
| `"separar_colores"` | el rojo y el azul se van cada uno a un lado: un golpe, un fallo. `fuerza` (píxeles) |
| `"tele"` | las líneas de una tele antigua. `fuerza` y `separacion` |
| `"viñeta"` | oscurece las esquinas. `fuerza` y `color` |

`deformar(funcion[, opciones])` es para hacer uno propio: la función recibe `(x, y, t)` en cada punto
de una rejilla de la pantalla y devuelve `[dx, dy]`, cuánto se mueve ahí la imagen, o
`[dx, dy, color]` para además teñirla. Opciones: `columnas` (24), `filas` (16), `zona` y `capa`.

Los filtros mueven y mezclan trozos de la imagen; no son *shaders*, que calculan cada píxel por
separado (no hay, por ejemplo, un filtro de blanco y negro). Mientras se usan, el juego se compone a su
resolución y luego se amplía, así que el texto suave se ve algo menos nítido en una ventana grande.
Los filtros y las sombras necesitan SDL 2.0.18 (2021) o más nuevo; con una anterior no hacen nada.

**Texto en una caja.** `texto_caja(t, x, y, ancho, alto[, opciones])` escribe el texto partido en
líneas dentro de la caja; si no cabe entero, la última línea acaba en `...` y devuelve lo que falta
(si cabe, `""`), para escribirlo en la página siguiente. Opciones: las de `texto()` (`fuente`,
`escala`, `color`, `alinear`, `capa`), `vertical` (`"arriba"`, `"centro"` o `"abajo"`: dónde va
dentro de la caja) y `medir` (verdadero: no escribe; solo dice lo que faltaría). Está escrita en
Lince.

**Letras.** Además de la fuente incluida, `fuente()` carga una fuente TrueType u OpenType
(`.ttf`, `.otf`, como las de Google Fonts) a un tamaño, o hace una con letras dibujadas en una
imagen (pixel art):

```lince
fijo LETRA = juego.fuente("redondita.ttf", 28)         # 28 píxeles de alto
fijo PIXEL = juego.fuente("letras.png", "ABCDEFGHIJKLMNÑOPQRSTUVWXYZ0123456789.,!?")

juego.texto("¡Hola, Ñandú!", 20, 20, {"fuente": LETRA})
juego.texto("PUNTOS: 120", 400, 20, {"fuente": PIXEL, "escala": 3, "color": [255, 220, 0], "alinear": "centro"})
juego.texto(dialogo, 40, 300, {"fuente": LETRA, "ancho": 560})     # parte las líneas por los espacios
```

| Función | Qué hace |
|---|---|
| `fuente(ruta, tamaño)` | una fuente `.ttf` u `.otf` a ese tamaño en píxeles. Las letras se dibujan una vez al cargarla, así que escribir es tan rápido como dibujar sprites. Trae el español entero (tildes, ñ, ü, ¿, ¡), comillas, guiones, puntos suspensivos y el euro, y junta los pares de letras que la fuente diga ("AV") |
| `fuente(imagen, caracteres[, opciones])` | una fuente hecha con las letras dibujadas en una imagen (o en su ruta), en el orden de `caracteres`. Cada letra se separa de la siguiente por columnas transparentes y cada fila de letras por filas transparentes. Si una letra tiene partes separadas (`"`, `%`), o es de ancho fijo, `{"celda": [ancho, alto]}` la parte en cuadros iguales. `separacion`: píxeles entre letras (1; 0 con `celda`); `espacio`: el ancho del espacio |

Con un diccionario de opciones en lugar de la escala, `texto()` admite `fuente`, `escala`, `color`
(con alfa: `[255, 255, 255, 128]`), `alinear` (`"izquierda"`, `"centro"` o `"derecha"`: `x` es
entonces el centro o el borde derecho) y `ancho` (parte en líneas para no pasar de ese ancho; los
saltos de línea `\n` también cuentan). Si a la fuente le falta una letra usa la más parecida: la mayúscula si no tiene
minúsculas, la letra sin tilde, o `?`. Los archivos de fuentes van dentro del juego al hacer
`lince compilar` o `lince repartir`, como las imágenes.

**Imágenes y sprites**

| Función | Qué hace |
|---|---|
| `imagen(ruta[, opciones])` | carga un PNG, JPG, BMP, GIF o TGA; devuelve `{"imagen", "ancho", "alto", "ruta"}`. Cargar la misma ruta dos veces no repite el trabajo. Opciones para imágenes descargadas: `fondo` (`"auto"`: el color de las esquinas, si la imagen no tiene transparencia; o un color, `[255, 255, 255]`) lo vuelve transparente, y `escala` (de 0 a 1) la reduce al cargarla, que queda mucho mejor que reducirla al dibujar. `colores` cambia colores: cada par `[de, a]` cambia el color `de` por `a` y también sus sombras y brillos (los de un tono parecido), conservando cuánto más claros u oscuros eran; así se le cambia la ropa a un personaje con un solo color, como el segundo jugador de un juego de lucha: `{"colores": [[[213, 89, 106], [70, 200, 120]]]}` (hasta 16 pares; los grises y los colores de otro tono no se tocan) |
| `sprite(filas, colores)` | crea una imagen a partir de texto, un carácter por píxel: `juego.sprite([".X.", "XXX"], {"X": [255, 0, 0]})`; los caracteres sin color son transparentes |
| `hoja(imagen o ruta[, cómo dividirla])` | una imagen con varios cuadros (los fotogramas de una animación, los tiles de un mapa) partida en esos cuadros; ver **Hojas de sprites** más abajo. También vale una imagen hecha con `sprite()` |
| `animar(imagen o ruta, tipo[, opciones])` | genera una animación a partir de un solo dibujo y la devuelve como hoja (ver abajo) |
| `guardar_imagen(imagen, ruta)` | guarda una imagen (un sprite, una hoja generada...) como `.png`, por ejemplo para retocarla en un editor |
| `dibujar(imagen, x, y[, opciones])` | dibuja la imagen; `opciones` es un diccionario con cualquiera de: `escala`, `ancho`, `alto`, `angulo` (grados), `espejo`, `voltear`, `centrado` (x, y es el centro), `alfa` (0–255), `color` (tinte), `blanco` (de 0 a 1: lo tiñe de blanco, el destello de cuando a alguien le dan), `mezcla` (`"sumar"`: lo dibujado se suma a lo de debajo y brilla, para energía, fuego y luces; `"multiplicar"`: oscurece, para sombras), `recorte` (`[x, y, ancho, alto]`), `cuadro` (el número de cuadro de una hoja; con una imagen normal, indica también `celda`: `[ancho, alto]` de cada cuadro) y `fila` (en una hoja con una animación por fila, cuenta `cuadro` dentro de esa fila) |

**Entrada**

| Función | Qué hace |
|---|---|
| `tecla(nombre)` · `tecla_pulsada(n)` · `tecla_soltada(n)` | mantenida / pulsada en este fotograma / soltada en este fotograma |
| `raton()` · `boton_raton(n)` · `clic(n)` · `boton_raton_soltado(n)` · `rueda()` | `[x, y]` · botón mantenido (1 izquierdo, 2 central, 3 derecho) · clic de este fotograma · soltado en este fotograma · giro de la rueda |
| `mandos()` · `mando_conectado(mando)` · `boton(nombre[, mando])` · `boton_pulsado(nombre[, mando])` · `boton_soltado(nombre[, mando])` · `eje(nombre[, mando])` | mandos conectados (hasta 4; `mando` va de 1 a 4; cada uno conserva su número aunque se desconecte otro, y al volver a conectarlo suele recuperarlo) · ¿está ese? · botones `a`, `b`, `x`, `y`, `lb`, `rb`, `inicio`, `atras`, `guia`, `arriba`, `abajo`, `izquierda`, `derecha`, `stick_izq`, `stick_der` · ejes `izq_x`, `izq_y`, `der_x`, `der_y` (−1 a 1) y gatillos `lt`, `rt` (0 a 1) |
| `cursor(visible)` · `capturar_raton(si)` · `movimiento_raton()` | muestra u oculta la flecha · encierra y oculta el ratón para apuntar (devuelve si se pudo) · `[dx, dy]` movido desde el fotograma anterior |
| `mando_tactil([opciones])` · `mando_tactil(falso)` | el mando de la pantalla táctil, como el de los juegos de móvil: a la izquierda una palanca que aparece donde se apoya el pulgar, y a la derecha los botones. **Sale solo** en un móvil (o con pantalla táctil) si alguna acción usa el mando, con los botones que usan (`"mando:a"`, `"mando:x"`...; `inicio` va arriba) y la palanca si usan la palanca izquierda o la cruceta; **se esconde** mientras haya un mando de verdad conectado (por Bluetooth o cable) y vuelve si se desconecta. Funciona como un mando de verdad (se suma al mando 1), así que un juego hecho para teclado y mando se juega en el móvil sin cambiar nada; la palanca también hace de cruceta. `mando_tactil(opciones)` lo ajusta: `botones`, `palanca`, `alfa` (120), `tamaño` (1) y `siempre` (verdadero: también en el ordenador, con el ratón, y aunque haya mando); `mando_tactil(falso)` lo quita, para un juego con controles propios. Se dibuja encima de todo, sin moverse con la cámara. Está escrito en Lince |
| `vibrar(segundos[, fuerza[, mando]])` | hace vibrar el móvil y los mandos conectados (fuerza de 0 a 1): un golpe, una explosión. Con `mando`, solo ese (el de un jugador: `jugadores()[0]["mando"]`). Donde no se puede, no hace nada |
| `inclinacion()` | `[x, y]` de -1 a 1: hacia dónde rodaría una bola sobre la pantalla del móvil (x a la derecha, y hacia abajo), según cómo se incline; `[0, 0]` sin acelerómetro (en el ordenador) |
| `acciones()` | `{nombre: [entradas]}`: las acciones definidas, con sus entradas como se escribieron (para enseñar los controles en un menú) |
| `mando_virtual(botones, ejes)` | para hacer un mando propio: deja pulsados esos botones (`["a"]`) y esos ejes (`{"izq_x": -0.5}`) en el mando 1 hasta que se cambien |
| `toques()` · `tactil()` | los dedos que hay en la pantalla táctil: una lista de `{"id", "x", "y", "nuevo"}` en coordenadas del juego (`nuevo`: empezó a tocar en este fotograma; `id` sigue al mismo dedo mientras no se levante). Sin pantalla táctil, el botón izquierdo del ratón cuenta como un dedo, para probarlo en el ordenador. Un toque muy rápido (baja y sube entre dos fotogramas) cuenta en un fotograma, en el mismo sitio que uno largo, y también como `clic()` · ¿hay pantalla táctil? (en un móvil, siempre) |
| `deslizamiento([opciones])` | el gesto de deslizar el dedo (o arrastrar con el botón izquierdo del ratón), en el fotograma en que se levanta; si no, `nulo`: `{"direccion": "arriba", "abajo", "izquierda" o "derecha", "dx", "dy", "desde": [x, y], "hasta": [x, y], "duracion"}` en coordenadas del juego. Solo cuenta el primer dedo que se apoya (los demás no cuentan hasta que se levantan todos), y un recorrido más corto que `"distancia"` es un toque. La dirección es la del eje con más recorrido; con los dos iguales, `nulo`. Opciones: `"distancia"` (en píxeles del juego, 48), `"zona"` (`[x, y, ancho, alto]`: solo los que empiezan ahí, acaben donde acaben), `"duracion_maxima"` (segundos, de tiempo real), `"diagonal"` (`"dominante"`, o `"ignorar"`: descarta los que van a `"margen_diagonal"` grados o menos de una diagonal). Si la app pasa a segundo plano a medias, el gesto se olvida. No cambia `toques()`, `raton()` ni `clic()` |
| `deslizando([opciones])` | mientras el primer dedo sigue apoyado, el gesto en curso: `{"desde", "hasta", "dx", "dy"}`; si no, `nulo` (para dibujar una flecha mientras se arrastra). Opción: `"zona"` |
| `editar(texto[, maximo])` · `texto_escrito()` | el texto con lo tecleado añadido y «borrar» aplicado (tildes y ñ incluidas) · lo tecleado en este fotograma |

**Acciones.** Un nombre para varias teclas, botones y ejes, así el juego funciona igual con teclado, ratón y mando:

```lince
juego.definir_accion("saltar", ["espacio", "w", "mando:a", "raton:izquierdo"])
juego.definir_accion("izquierda", ["izquierda", "a", "mando:izquierda", "mando:izq_x-"])
juego.definir_accion("derecha", ["derecha", "d", "mando:derecha", "mando:izq_x+"])

si juego.accion_pulsada("saltar") { vy = -500 }
x = x + juego.direccion("izquierda", "derecha") * 200 * juego.dt()   # gradual con el stick
```

| Función | Qué hace |
|---|---|
| `definir_accion(nombre, entradas)` | crea o sustituye la acción. Entradas: una tecla (`"espacio"`), `"mando:a"` (botón de cualquier mando), `"mando2:a"` (del mando 2), `"mando:izq_x-"` / `"mando:izq_x+"` (eje hacia un lado), `"raton:izquierdo"` / `"raton:central"` / `"raton:derecho"`, `"pantalla:x,y,ancho,alto"` (un botón en la pantalla táctil: cuenta mientras haya un dedo dentro de ese rectángulo; el juego lo dibuja como quiera), `"inclinacion:x-"` / `"inclinacion:x+"` / `"inclinacion:y-"` / `"inclinacion:y+"` (inclinar el móvil hacia ese lado: gradual, entera con media inclinación, y nada si apenas se inclina) |
| `accion(n[, jugador])` · `accion_pulsada(n[, jugador])` · `accion_soltada(n[, jugador])` | mantenida / empieza en este fotograma / termina en este fotograma. Con `jugador`, solo con lo suyo (ver **Varios jugadores**, abajo) |
| `direccion(negativa, positiva[, jugador])` | de −1 a 1: entero con teclas, gradual con el stick |

Para escribir un nombre (por ejemplo para un récord): `nombre = juego.editar(nombre, 10)` en cada fotograma y `juego.tecla_pulsada("entrar")` para terminar.

**Sonido**

| Función | Qué hace |
|---|---|
| `sonido(ruta)` | carga un `.wav` o un `.ogg` (Ogg Vorbis, mucho más pequeño: mejor para la música); devuelve `{"sonido", "duracion", "ruta"}` |
| `reproducir(sonido[, opciones])` | lo hace sonar (se mezclan hasta 32 a la vez); devuelve el número de la voz. Opciones: `volumen` (0 a 1), `bucle`, `lado` (−1 izquierda, 0 en medio, 1 derecha: que suene de donde pasa), `tono` (1 normal, 2 una octava más agudo y el doble de rápido, 0,5 más grave; variarlo un poco, de 0,9 a 1,1, hace que un golpe repetido no suene siempre igual), `grupo` (`"efectos"`, el de siempre; `"voces"` o `"musica"`), `fundido` (segundos que tarda en subir desde 0), `amortiguado` (0 nítido a 1 apagado: lo que suena tras una puerta o al fondo de la sala) y `nitido` (esta voz no la toca `amortiguar()`) |
| `reproducir_en(sonido, x, y[, opciones])` · `mover_voz(voz, x, y)` | como `reproducir`, pero suena por la izquierda o por la derecha según dónde se ve el punto (x, y) del mundo, y más bajo cuanto más lejos queda de la pantalla: a `alcance` píxeles fuera (la mitad del ancho de la pantalla) ya no se oye. `mover_voz` lo vuelve a calcular, para lo que suena mientras se mueve; devuelve si sigue sonando |
| `cambiar_voz(voz, opciones)` · `sonando(voz)` | cambia lo que ya suena (`volumen`, `lado`, `tono`, `grupo`, `amortiguado`, `nitido`, y `fundido`: los segundos en que cambia el volumen y la amortiguación) y devuelve si sigue sonando · ¿sigue sonando? |
| `detener([voz[, segundos]])` | para esa voz (con segundos, bajando poco a poco) o, sin argumento, todo |
| `musica(ruta o sonido[, opciones])` · `musica(nulo[, opciones])` | suena en bucle y sustituye a la anterior / la para. Opciones: `volumen` (0,6) y `fundido` (los segundos en que la anterior se va bajando mientras la nueva entra subiendo; con `nulo`, lo que tarda en apagarse). Con la ruta de un `.ogg` (`juego.musica("tema.ogg")`) se lee poco a poco mientras suena: una canción de 3 minutos ocupa unos cientos de KB en vez de unos 30 MB. Si ya suena esa misma, solo cambia el volumen (no vuelve a empezar al recargar en caliente) |
| `volumen([v])` · `volumen(grupo[, v])` | volumen general de 0 a 1 · el de un grupo (`"efectos"`, `"musica"` o `"voces"`), que se multiplica por el general: para el menú de opciones (`juego.volumen("musica", 0.5)`). Los diálogos suenan en `"voces"` |
| `amortiguar([cuanto[, opciones]])` | apaga la mezcla entera, como oírla desde otra habitación o debajo del agua: 0 es nítido y 1 muy apagado. No es bajar el volumen — se van los agudos y queda el cuerpo del sonido. Las voces con `nitido` no pasan por aquí, así que se puede amortiguar todo y dejar un detalle sonando claro. Opción: `fundido` (los segundos que tarda en llegar). Sin argumentos, dice cuánto hay puesto |
| `pitido(frecuencia, segundos[, volumen])` | tono sencillo, sin archivos: `pitido(440, 0.1)`; devuelve el número de la voz, como `reproducir()` |
| `crear_tono(frecuencia, segundos[, opciones])` | un tono sostenido como sonido, sin archivos, para las capas de ambiente (un zumbido, un murmullo). Opciones: `forma` (`"seno"`, `"cuadrada"`, `"sierra"`, `"triangulo"` o `"ruido"`) y `volumen`. No lleva rampa en los extremos y dura un número entero de ciclos, así que en bucle empalma sin chasquido (la duración que devuelve puede ser un pelo menor que la pedida, por eso) |
| `efecto(tipo[, opciones])` | genera y hace sonar un efecto al estilo de los juegos de 8 bits, sin archivos: `"moneda"`, `"salto"`, `"disparo"`, `"explosion"`, `"golpe"`, `"subir"`, `"clic"` o `"perder"`. Cada vez suena un poco distinto. Opciones: `volumen` (0,5), `tono` y `largo` (multiplican la frecuencia y la duración: `{"tono": 1.5}` más agudo) y `semilla` (siempre el mismo sonido) |
| `crear_efecto(tipo[, opciones])` | el efecto como sonido, para `reproducir()` o `guardar_sonido()`; sin `semilla` usa la 1 |
| `guardar_sonido(sonido, ruta)` | guarda un sonido como `.wav` |

**Colisiones y animación**

| Función | Qué hace |
|---|---|
| `colision(a, b)` | ¿se tocan? Cada uno es un punto `[x, y]`, una caja `[x, y, ancho, alto]` (o un diccionario con `x`, `y`, `ancho` y `alto`: un personaje, un cuerpo de la física) o un círculo `{"centro": [x, y], "radio": r}` |
| `caja(cosa, x, y[, opciones])` | el rectángulo `[x, y, ancho, alto]` de lo que se ve de verdad al dibujar `cosa` (una imagen, una hoja o un animador) con esas mismas `x`, `y` y opciones, sin el hueco transparente de alrededor (ver abajo) |

Las cajas pueden ser las que da `caja()`, o lo que mueve `juego.mapa.mover` (un diccionario con
`x`, `y`, `ancho` y `alto`): `juego.colision(yo, enemigo)`. Un clic en un botón es un punto en una
caja: `juego.colision(juego.raton(), boton)`; y una bala redonda, un círculo:
`juego.colision({"centro": [bala["x"], bala["y"]], "radio": 4}, enemigo)`.
| `cuadro(cuadros, por_segundo[, desde[, repetir]])` | el cuadro de una animación que toca ahora: de 0 a `cuadros` − 1, o el elemento que toca si `cuadros` es una lista (`[0, 1, 2, 1]`). `desde` es el `tiempo()` en que empezó; con `repetir` falso se queda en el último |

**Movimiento suave.** Para que las cosas no aparezcan de golpe: un menú que entra desde un lado,
una moneda que vuela al marcador, un título que cae y rebota, una cámara que sigue al jugador sin
tirones.

```lince
sea inicio = juego.tiempo()                                   # cuando empieza el movimiento
# en cada fotograma:
sea y = juego.suavizar(-80, 120, 0.8, inicio, "rebote")       # cae de -80 a 120 en 0,8 s y rebota
juego.texto("¡NIVEL 2!", 400, y, {"fuente": LETRA, "alinear": "centro"})
camara_x = juego.acercar(camara_x, jugador_x - 400, 6)        # la cámara va detrás, frenando al llegar
```

| Función | Qué hace |
|---|---|
| `suavizar(desde, hasta, segundos, inicio[, curva])` | el valor que toca ahora en un cambio de `desde` a `hasta` que empezó en `inicio` (un `tiempo()`) y dura `segundos`. Antes de empezar da `desde`, y al acabar, `hasta`. Valen números o listas de números del mismo largo: `[x, y]`, un color... |
| `acercar(actual, objetivo, rapidez)` | un paso de `actual` hacia `objetivo` en este fotograma, más largo cuanto más lejos, así que frena al llegar. Con rapidez 10 recorre en una décima de segundo unos dos tercios de lo que le falta, vaya el juego a los fotogramas que vaya. También con listas |
| `curva(nombre, t)` | cuánto del camino se ha hecho en el momento `t` (de 0 a 1), para usar las curvas en cualquier cosa |

Las curvas: `"lineal"` (igual todo el rato), `"suave"` (arranca y frena poco a poco; la que se usa si no
se dice), `"entrar"` (arranca despacio), `"salir"` (frena al final), `"rebote"` (rebota al llegar, como
una pelota), `"elastico"` (se pasa y vibra, como un muelle) y `"atras"` (se pasa un poco y vuelve).

**Hojas de sprites.** La manera tradicional de animar: todos los fotogramas dibujados en una sola
imagen, uno al lado del otro (y, si hay varias animaciones, una por fila). `hoja()` la divide
en cuadros, que se numeran desde 0 de izquierda a derecha y de arriba abajo:

```lince
fijo HEROE = juego.hoja("heroe.png")                                # se divide sola
juego.dibujar(HEROE, x, y, {"cuadro": juego.cuadro(HEROE["cuadros"], 8)})   # 8 cuadros por segundo
```

| Cómo dividirla | Qué hace |
|---|---|
| `hoja("heroe.png")` | sola: busca las figuras (cada trozo de dibujo separado de los demás por fondo), las agrupa en filas y las ordena de izquierda a derecha. Pueden medir distinto y estar desordenadas: se copian a una hoja nueva en rejilla, cada una centrada en su celda y, dentro de su fila, a la misma altura que en la original (los pies alineados, y un salto sigue en el aire). Los trocitos sueltos (una gota, una chispa) se unen a la figura más cercana. Si la imagen no tiene transparencia (un JPG con fondo blanco), quita el fondo sola |
| `hoja("heroe.png", {"columnas": 6, "filas": 2})` | en cuadros iguales, diciendo cuántos hay (`filas` es 1 si no se dice). Para hojas en rejilla, sobre todo si un fotograma toca al de al lado o el personaje cambia de sitio dentro de su cuadro |
| `hoja("tiles.png", 16)` · `hoja("tiles.png", 16, 24)` | en cuadros iguales, diciendo lo que mide cada uno (lo normal en los tiles) |

Las dos últimas admiten `separacion` (píxeles entre cuadros) y `margen` (alrededor), como en muchas
hojas descargadas: `hoja("tiles.png", 16, {"separacion": 1})`. Las tres admiten `fondo`, `escala` y `colores`,
como `imagen()`: para una hoja enorme, `hoja("explorador.jpg", {"escala": 0.15})` (los tamaños de la
última se dan en píxeles de la imagen original). Quitar el fondo rellena desde los bordes de la
imagen, así lo que es del mismo color pero está dentro del dibujo (ojos, calcetines blancos) se
queda. Un número de cuadro fuera de rango
da la vuelta (−1 es el último). La hoja devuelta lleva `"cuadros"`, `"celda"` (`[ancho, alto]` de
cada cuadro), `"columnas"`, `"filas"` y `"por_fila"` (cuántos cuadros hay en cada fila) y
`"origen"`: una lista con el `[x, y, ancho, alto]` de cada cuadro **en la imagen original** (antes de
quitar el fondo o reducirla con `escala`). Con la hoja «sola» dice dónde estaba cada figura que se
encontró, y sirve para numerar las figuras sobre la imagen original y ver si se ha unido o partido alguna.

Para no usar algunos cuadros (uno repetido, o unos del principio en que el personaje está
girándose), `quitar`: los que quedan se vuelven a numerar seguidos desde 0, así el resto del juego
no tiene que saber nada. También vale con una hoja ya hecha: `hoja(OTRA, {"quitar": [5]})`.
`"cuadros"`, `"columnas"`, `"filas"` y `"por_fila"` cuentan los cuadros que **quedan**, pero la imagen de la
hoja (la que guarda `guardar_imagen()`) conserva su rejilla entera, con el hueco de los cuadros quitados;
`"celda"` es el tamaño de cada celda de esa imagen.

`hoja()`, `imagen()`, `guardar_imagen()`, `pisadas()` y `caja()` también funcionan **sin ventana** (sin llamar a `juego.abrir()`),
para herramientas que solo preparan imágenes: no hace falta SDL2 ni pantalla. Las imágenes cargadas así
se pueden dibujar luego, cuando se abra la ventana.

```lince
fijo CORRE = juego.hoja("corre.png", {"quitar": [0, 1, 2]})
```

Si cada fila es una animación, `fila` elige cuál y `cuadro` cuenta dentro de ella (y da la
vuelta al llegar al final de la fila):

```lince
fijo PJ = juego.hoja("personaje.png")                   # fila 0: andar, fila 1: saltar...
sea fila = 0
si saltando { fila = 1 }
juego.dibujar(PJ, x, y, {"fila": fila, "cuadro": juego.cuadro(PJ["por_fila"][fila], 10)})
```

**Pisadas.** Para que los pasos suenen justo cuando el pie toca el suelo, `pisadas(hoja[, fila])`
mira los cuadros y devuelve en cuáles hay una pisada: cuando aterriza un pie (tras ir por el aire,
o al lado del otro) o cuando el pie de delante aparece más adelante que en el cuadro anterior
(andando, con los dos pies casi siempre en el suelo). Supone que el personaje mira a la derecha y
que la animación da la vuelta (el último cuadro va antes del primero). Con un tercer argumento,
`pisadas(hoja, fila, cuadros)`, mira esa secuencia (una lista de cuadros de la fila, o cuántos
desde el 0) y da las posiciones dentro de ella; `fila` puede ser `nulo` para toda la hoja. Se
calcula una vez por hoja y secuencia. `cuadros_de(hoja[, fila])` dice cuántos cuadros con dibujo
tiene esa fila (en una rejilla no cuentan las celdas vacías del final). Los sonidos los pones tú:

```lince
fijo PASOS = juego.pisadas(CORRE)                     # por ejemplo [1, 7, 13, 19, 26, 31]
fijo PASO = juego.sonido("paso.wav")
# en cada fotograma, cuando cambia el cuadro:
si cuadro != anterior y PASOS.contiene(cuadro) { juego.reproducir(PASO) }
```

La otra manera de tener una animación es generarla a partir de un solo dibujo con `animar()`
(abajo), que también da una hoja y se dibuja igual. Así se puede empezar con una generada y
cambiarla después por la dibujada a mano sin tocar el resto del juego.

**Recarga en caliente de las hojas.** Si cambia en el disco la imagen de una hoja con el juego
en marcha (la retocas en un editor, o la vuelves a generar), la hoja se rehace sola: se vuelve a
quitar el fondo, a reducir y a dividir como se pidió. Todo lo que la usa ve los cuadros nuevos al
momento, también los animadores guardados en variables. Si cambió de forma (otro número de
cuadros, otro tamaño de celda), el programa se vuelve a ejecutar como al guardar el código,
conservando las variables, para que `["cuadros"]`, `["celda"]` y lo demás se pongan al día.

**Animador.** Lleva por ti qué animación toca, desde cuándo, si se repite o se queda en el último
cuadro, cuál va después y cuándo pisa un pie. Todo su estado va dentro, así que no hay que
llevar tiempos ni números de cuadro:

```lince
fijo NINO = juego.hoja("explorador.png")
sea pj = juego.animador(NINO, {
    "andar":  {"fila": 0, "por_segundo": 10},
    "saltar": {"fila": 2, "por_segundo": 12, "repetir": falso, "siguiente": "quieto"},
    "quieto": {"fila": 2, "cuadros": [0]}
})
fijo PASO = juego.sonido("paso.wav")

# en cada fotograma:
si juego.accion_pulsada("saltar") {
    juego.animacion(pj, "saltar")                   # al acabar pasa sola a "quieto"
} sino si pj["actual"] != "saltar" {
    si andando {
        juego.animacion(pj, "andar")                # si ya estaba andando, sigue por donde iba
    } sino {
        juego.animacion(pj, "quieto")
    }
}
si juego.pisada(pj) { juego.reproducir(PASO) }       # un pie acaba de tocar el suelo
juego.dibujar(pj, x, y, {"centrado": verdadero, "espejo": mira_izquierda})
```

| Función | Qué hace |
|---|---|
| `animador(hoja, animaciones[, inicial])` | crea el animador. Cada animación tiene un nombre y un diccionario con: `fila` (de la hoja; si no se dice, todos los cuadros), `cuadros` (cuáles y en qué orden, contando dentro de la fila: `[0, 1, 2, 1]`), `por_segundo` (10), `repetir` (verdadero; falso: se queda en el último cuadro), `siguiente` (la que va después de una que no se repite), `pisadas` (verdadero, falso o la lista de cuadros con pisada; si no se dice, se calculan en las que se repiten), `golpes` y `cancelar` (ver **Peleas**) y `hoja` (si esa animación está en otra hoja, por ejemplo una de `animar()`). Empieza con `inicial`, o con la primera. Sin `cuadros`, una animación de una hoja en rejilla no cuenta las celdas vacías del final de su fila (una fila de 8 celdas con 6 dibujos es una animación de 6 cuadros) |
| `animacion(animador, nombre[, desde_el_principio])` | pone esa animación. Si ya estaba puesta sigue por donde iba (se puede llamar en cada fotograma), salvo que se pida `desde_el_principio` |
| `dibujar(animador, x, y[, opciones])` | dibuja el cuadro que toca, con las mismas opciones que una imagen |
| `pisada(animador)` | ¿ha tocado un pie el suelo desde la última vez que se preguntó? Llámala una vez por fotograma |
| `acabada(animador)` | ¿ha llegado al final una animación que no se repite? |
| `golpe(animador, x, y[, opciones])` · `libre(animador)` | la caja con la que golpea ahora (o `nulo`) · ¿se puede pasar ya a otra animación? Ver **Peleas** |

**Choques con lo que se ve.** En una hoja cada cuadro es una celda del mismo tamaño, y la figura
no la llena: en una hoja descargada o hecha con IA suele haber mucho hueco transparente alrededor,
y cambia de un cuadro a otro (las piernas abiertas son más anchas). Chocar con la celda es chocar
con el aire. `caja()` da el rectángulo de lo que se ve en el cuadro que toca, colocado como lo pone
`dibujar()` con las mismas opciones (`escala`, `ancho`, `alto`, `centrado`, `espejo`, `voltear`, y
`cuadro` y `fila` con una hoja; con un animador, el cuadro que toca ahora). Se calcula al dividir la
hoja, así que no cuesta nada pedirla en cada fotograma. `margen` la encoge por cada lado, en píxeles
de pantalla (o la agranda si es negativo), para que un choque de refilón no cuente. El ángulo no se
tiene en cuenta. Con `"trozo": [x, y, ancho, alto]`, en vez de lo que se ve coloca ese rectángulo
de la celda (medido con el personaje mirando a la derecha): es lo que hace `golpe()`.

```lince
fijo OPCIONES = {"escala": 2, "centrado": verdadero}
juego.dibujar(pj, x, y, OPCIONES)
si juego.colision(juego.caja(pj, x, y, OPCIONES), juego.caja(PINCHO, px, py)) { vidas = vidas - 1 }
```

Para moverse por un mapa de casillas suele ir mejor un rectángulo fijo (el ancho del cuerpo y la
altura de pie): si la caja cambiara con cada cuadro, al andar el personaje se engancharía en las
paredes. `caja()` es para los golpes, los pinchos, las monedas y los enemigos.

**Vídeos.** `juego.video` pone un vídeo `.mpg` (MPEG-1 con sonido MP2): una presentación, una escena
animada o un fondo que se mueve.

```lince
sea intro = juego.video.abrir("intro.mpg")
mientras juego.abierto() y no juego.video.acabado(intro) {
    juego.video.dibujar(intro, 0, 0, {"ancho": juego.ancho(), "alto": juego.alto()})
    si juego.tecla_pulsada("espacio") { juego.video.parar(intro) }      # saltárselo
    juego.presentar()
}
```

| Función | Qué hace |
|---|---|
| `abrir(ruta[, opciones])` | lo lee, parado al principio. Opciones: `repetir` (falso), `volumen` (1; con 0, sin sonido) y `grupo` (`"efectos"`, `"musica"` o `"voces"`). Lleva `"ancho"`, `"alto"` y `"duracion"` |
| `dibujar(v, x, y[, opciones])` | lo que toca ahora, con las opciones de `dibujar`. Empieza, y suena, la primera vez |
| `avanzar(v)` | lo mismo sin dibujarlo: después, `v` vale como una imagen |
| `acabado(v)` · `parar(v)` | si ha llegado al final · lo corta, con su sonido |

Un vídeo sin sonido que se deja de dibujar sigue luego por donde iba. Para convertir un `.mp4`:
`ffmpeg -i otro.mp4 -c:v mpeg1video -q:v 4 -c:a mp2 -f mpeg intro.mpg` (MPEG-1 pide 24, 25, 30, 50 o 60
fotogramas por segundo: si se queja, añade `-r 25`). El formato es antiguo y ocupa más que un `.mp4`: unos
15 a 30 MB por minuto a 1280 × 720. El sonido se carga entero: es para vídeos de unos minutos.

**Huesos.** Un personaje puede ser unas pocas piezas que cuelgan de huesos, en vez de una hoja con
cada cuadro dibujado: la animación dice cuánto gira cada hueso y en qué segundo, y sale suave a
cualquier velocidad, se mezcla con la siguiente y sirve para otro personaje cambiando las piezas.

```lince
sea yo = juego.huesos.crear({
    "huesos": {
        "cuerpo": {"y": -40},                          # x, y (0, 0) y "angulo" (0), desde su padre
        "brazo":  {"padre": "cuerpo", "y": -22}},      # sin padre, desde los pies
    "piezas": [                                        # en el orden en que se dibujan
        {"hueso": "cuerpo", "imagen": "cuerpo.png", "y": -12},    # x, y: el centro, desde su hueso
        {"hueso": "brazo", "imagen": "brazo.png", "y": 8}],
    "animaciones": {
        "saludar": {"segundos": 1, "claves": {
            "brazo": [[0, -150], [0.5, -110], [1, -150]]}}}})     # [segundo, ángulo[, x, y]]
# en cada fotograma:
juego.huesos.animar(yo, "saludar")
juego.huesos.dibujar(yo, x, y, {"espejo": mira_izquierda})
```

| Función | Qué hace |
|---|---|
| `huesos.crear(datos)` | el esqueleto; `datos` es un diccionario como el de arriba o la ruta de un `.json` con lo mismo. Una pieza admite `x`, `y`, `angulo`, `escala` y, si su imagen es una hoja, `cuadro` y `fila`. Una animación, `repetir` (verdadero) y `curva` (`"suave"`, las de `suavizar`) |
| `huesos.animar(esqueleto, nombre[, mezcla])` | pone esa animación; si ya estaba, sigue por donde iba. `mezcla` son los segundos que tarda en pasar de una a otra (0.12). Con `nulo`, la postura de reposo |
| `huesos.dibujar(esqueleto, x, y[, opciones])` | lo dibuja con los pies en `x`, `y`. Opciones: `escala`, `espejo`, `angulo`, `alfa`, `color`, `blanco`, `mezcla` y `capa` |
| `huesos.punto(esqueleto, hueso, x, y[, opciones])` | `[x, y, ángulo]` de donde empieza ese hueso si se dibuja así: para poner una espada en la mano o saber de dónde sale la bala. Con `"dentro": [x, y]`, un punto medido desde el hueso |
| `huesos.acabada(esqueleto)` | ¿ha terminado una animación que no se repite? |

`esqueleto["giros"]["brazo"] = 30` suma ese giro al hueso, por encima de la animación: un brazo que
apunta al ratón, una cabeza que mira. Cada personaje que se mueve por su cuenta es un esqueleto
suyo (las imágenes no se repiten). Al compilar o repartir el juego, un `.json` de huesos nombrado en
el código va dentro con las imágenes de sus piezas. Las piezas son rígidas: no se doblan ni se estiran.

**Peleas.** En un juego de lucha o un beat'em up no basta con saber dónde está el cuerpo: hay que
saber con qué golpea cada cuadro (el puño estirado, la espada, el pie) y en cuáles no golpea
nada. Cada animación del animador puede llevar `"golpes"`: una lista de `[cuadro, x, y, ancho,
alto]`, la caja que golpea en ese cuadro (contado en la secuencia de la animación, como
`pisadas`), medida dentro de la celda con el personaje mirando a la derecha. `golpe()` la da
colocada como la pone `dibujar()` con las mismas opciones (también girada con `espejo`), o `nulo`
si en el cuadro que toca no golpea. Con `"cancelar": n`, desde ese cuadro se puede pasar a otra
animación sin esperar a que acabe: así se encadenan los golpes de un combo. `libre()` dice si ya
se puede (también si la animación se repite o ya acabó).

```lince
sea pj = juego.animador(LUCHADOR, {
    "quieto":  {"fila": 0},
    "golpe1":  {"fila": 3, "cuadros": [0, 1, 1], "repetir": falso, "siguiente": "quieto",
                "golpes": [[1, 38, 24, 12, 12]], "cancelar": 2},
    "golpe2":  {"fila": 3, "cuadros": [2, 3, 3], "repetir": falso, "siguiente": "quieto",
                "golpes": [[1, 36, 26, 12, 12]]}
})
# en cada fotograma:
si juego.libre(pj) y juego.combo(["golpe"], 0.25) {
    si pj["actual"] == "golpe1" { juego.animacion(pj, "golpe2", verdadero) } sino { juego.animacion(pj, "golpe1", verdadero) }
    ataque = ataque + 1                                # cada ataque golpea una vez a cada enemigo
}
sea g = juego.golpe(pj, x, y, {"espejo": mira < 0})
si g != nulo {
    para cada diccionario e en enemigos {
        si e["golpeado_por"] != ataque y juego.colision(g, cuerpo(e)) {
            e["golpeado_por"] = ataque
            e["vida"] = e["vida"] - 1
            e["destello"] = juego.tiempo()           # y al dibujarlo: {"blanco": ...}
            juego.congelar(0.05)                     # el parón que hace que el golpe pese
            juego.temblor(2)
        }
    }
}
```

| Función | Qué hace |
|---|---|
| `golpe(animador, x, y[, opciones])` | la caja `[x, y, ancho, alto]` con la que golpea ahora, o `nulo`. Si en el mismo cuadro hay varias, las junta. Una animación que no se repite deja de golpear al acabar |
| `libre(animador)` | ¿se puede cambiar ya de animación? (se repite, ha acabado o ha llegado a su `cancelar`) |
| `combo(acciones[, segundos[, jugador]])` | ¿se han pulsado esas acciones en ese orden en los últimos `segundos` (0,5)? Puede haber otras pulsaciones en medio. Al dar verdadero, esas pulsaciones se gastan y ya no valen para otro combo, así que se pregunta antes por los largos: `["abajo", "adelante", "golpe"]` antes que `["golpe"]`. Con una sola acción sirve para no perder una pulsación que llega un poco antes de que el personaje pueda atacar: `combo(["golpe"], 0.25)` |
| `congelar(segundos)` | para el juego ese tiempo (de verdad, no del juego): `dt()` da 0, y las animaciones, las partículas, `suavizar()` y `tiempo()` se quedan quietos. Unas centésimas al acertar un golpe (0,05 uno flojo, 0,1 uno fuerte) es lo que hace que se note. Los fundidos de las escenas y el temblor siguen |
| `velocidad([v])` | lo rápido que pasa el tiempo del juego: 1 normal, 0,3 cámara lenta (el golpe final), 0 pausa. Sin nada, dice la que hay |
| `temblor(fuerza[, segundos])` | la cámara tiembla hasta `fuerza` píxeles y se calma en `segundos` (0,3). Lo que se dibuja después de `camara()` (el marcador) no tiembla |
| `mantenida(acción[, margen[, jugador]])` | cuántos segundos lleva pulsada (0 si no lo está). Con `margen`, si se soltó hace menos de esos segundos dice cuánto estuvo pulsada: para los golpes cargados, como «mantener atrás un segundo y luego adelante y patada» (al pulsar adelante, atrás ya se ha soltado): `mantenida("atras", 0.3) >= 1 y combo(["adelante", "patada"], 0.3)`. Se puede volver a definir la acción sin perder la carga |
| `pulsaciones(acción[, segundos[, jugador]])` | cuántas veces se ha pulsado en los últimos `segundos` (0,5), también las que ya ha gastado `combo()`: para los golpes de machacar un botón (`pulsaciones("puño", 0.6) >= 4`) o para soltarse de un agarre |

`combo()` mira las acciones de `definir_accion()`. «Adelante» depende de hacia dónde mire el
personaje: `combo(["abajo", "derecha", "golpe"])` si mira a la derecha. Los combos no pierden
pulsaciones durante `congelar()`: se miden en tiempo de verdad.

`combo`, `mantenida` y `pulsaciones` están escritas en Lince, encima de tres funciones de C que
también se pueden usar para hacer otras parecidas:

| Función | Qué hace |
|---|---|
| `historial(segundos[, acciones])` | las pulsaciones de los últimos `segundos` (solo las de esas acciones, si se dicen), de la más antigua a la última. Cada una es `{"accion", "hace", "id", "gastada"}`: `hace` son los segundos que han pasado, en tiempo de verdad. Da `nulo` si alguna de las acciones no está definida |
| `gastar(ids)` | marca esas pulsaciones (por su `id`) como gastadas, como hace `combo()` |
| `estado_accion(acción[, jugador])` | `{"pulsada", "mantenida", "soltada_hace", "duro"}`: si está pulsada, cuántos segundos lleva, hace cuánto se soltó (-1 si nunca) y cuánto duró pulsada la última vez. `nulo` si no está definida |

La inteligencia de los enemigos se escribe en Lince, normalmente como una máquina de estados: un
`"estado"` en el diccionario de cada uno (acercarse, atacar, esperar, recibir, por los aires, en el
suelo...) y lo que hace en cada uno, con `tiempo()` para saber cuánto lleva. Un truco de los
beat'em up: que solo ataque uno a la vez y los demás ronden a cierta distancia, y que cada ataque
empiece con un amago de unas décimas para que se pueda esquivar.

Se pueden leer `pj["actual"]` (el nombre de la animación) y `pj["cuadro"]` (el cuadro de la hoja
que se dibujó). Ejemplo: `10_paseo`, con las tres animaciones generadas por `animar()`.

**Animaciones generadas.** Con un solo dibujo del personaje (quieto y, para andar, de perfil
mirando a la derecha), `animar()` hace los cuadros de una animación:

```lince
fijo ANDAR = juego.animar("pj.png", "andar")            # o un sprite hecho con texto
juego.dibujar(ANDAR, x, y, {"cuadro": juego.cuadro(ANDAR["cuadros"], 10), "centrado": verdadero})
juego.guardar_imagen(ANDAR, "pj_andar.png")             # para retocarla a mano, si quieres
```

| Tipo | Qué hace |
|---|---|
| `"andar"` · `"correr"` | mueve las piernas: busca las filas de abajo con hueco en medio (las dos piernas), las balancea por turnos y levanta el pie de la que avanza, mientras el cuerpo baja un poco al apoyar los dos pies. Si no encuentra piernas separadas usa el 30 % de abajo del dibujo. Para un dibujo de frente, `{"vista": "frente"}`: los pies suben por turnos, sin avanzar |
| `"respirar"` | se estira y se encoge un poco: para cuando está quieto |
| `"saltar"` | se agacha, sale estirado y vuelve a su forma (la subida la haces tú) |
| `"golpe"` | destello blanco y sacudida, al recibir daño |
| `"morir"` | da un saltito y cae de lado |
| `"flotar"` · `"girar"` | sube y baja · da una vuelta entera |

Opciones: `cuadros` (por defecto 8; 6 en correr y saltar, 4 en golpe), `intensidad` (1 es lo
normal; 2, el doble de movimiento), `vista` (`"lado"` o `"frente"`), y si no acierta con las piernas,
`piernas` (cuántas filas de abajo son las piernas) y `centro` (la columna que las separa).

Funciona mejor con pixel art pequeño (de 16 a 48 píxeles de alto) y con las piernas separadas
por al menos un píxel transparente. Cada cuadro es algo mayor que el dibujo (lo que asoma al
moverse; la hoja dice cuánto en `"relleno"`, `[x, y]` por cada lado) y el dibujo queda en el centro,
así que con `"centrado"` se dibuja en el mismo sitio que el original. Si la imagen cambia en el
disco con el juego en marcha, sus animaciones se rehacen solas. En las de andar y correr,
`pisadas()` y el animador saben exactamente en qué cuadros apoya el pie (los hizo Lince).
Ejemplo: `10_paseo`, que usa
las dos maneras (el personaje, generado; los pájaros, con una hoja dibujada a mano que se divide sola).

**Mapas de casillas.** Un nivel escrito con texto, un carácter por casilla, para cualquier juego 2D:
plataformas, vista cenital (mazmorras, laberintos, RPG), puzles por casillas...

```lince
fijo NIVEL = juego.mapa.crear([
    "##########",
    "#P...*...#",
    "#..####..#",
    "##########"
], 32)
sea yo = {"x": 40, "y": 40, "ancho": 20, "alto": 20, "vx": 0, "vy": 0}
# en cada fotograma:
yo["vx"] = juego.direccion("izquierda", "derecha") * 150
yo["vy"] = juego.direccion("arriba", "abajo") * 150      # o, en un juego de plataformas, gravedad
juego.mapa.mover(NIVEL, yo)                            # se mueve sin atravesar las paredes
juego.mapa.dibujar(NIVEL, {"#": [80, 70, 100]})
```

| Función | Qué hace |
|---|---|
| `mapa.crear(filas, tamaño[, opciones])` | crea el mapa (un carácter ASCII por casilla; `tamaño` en píxeles). Opciones: `"solidos"` (los caracteres que son pared; `"#"` por defecto), `"plataformas"` (se atraviesan desde abajo y se pisan desde arriba, como en los juegos de plataformas) y `"bordes"`: fuera del mapa es pared por los `"lados"` (por defecto: se puede caer por un hoyo), por `"todos"` o por `"ninguno"`. Devuelve `{"mapa", "columnas", "filas", "tamaño", "ancho", "alto"}` |
| `mapa.mover(mapa, cosa[, dt])` | mueve `cosa` (un diccionario con `x`, `y`, `ancho`, `alto`, `vx`, `vy`) según su velocidad sin atravesar paredes: al chocar se arrima y esa velocidad pasa a 0. Deja en `cosa` `"en_suelo"` y `"techo"` (lógicos) y `"pared"` (−1 izquierda, 1 derecha, 0). La gravedad, si la hay, la sumas tú a `vy` |
| `mapa.casilla(mapa, c, f)` · `mapa.poner(mapa, c, f, carácter)` | lee o cambia una casilla (coger una gema, abrir una puerta, romper un bloque); fuera del mapa `mapa.casilla` da `""` |
| `mapa.solido(mapa, c, f)` · `mapa.casilla_en(mapa, x, y)` | ¿es pared? · `[columna, fila]` de un punto en píxeles |
| `mapa.buscar(mapa, caracteres)` | lista de `[columna, fila]` con esos caracteres: dónde empieza el jugador, dónde están las monedas o los enemigos |
| `mapa.camino(mapa, [c1, f1], [c2, f2][, diagonales])` | el camino más corto sin atravesar paredes, como lista de `[columna, fila]` sin la de salida (`[]` si no hay). Para enemigos que persiguen |
| `mapa.dibujar(mapa, aspecto)` | dibuja las casillas que se ven (respeta la cámara); `aspecto` da a cada carácter un color, una imagen o un tile de una hoja (ver abajo). Los caracteres que no aparecen no se dibujan |

**Tiles.** Lo normal es dibujar los niveles con una hoja de tiles (un PNG con todos los tiles en
rejilla, hecho con cualquier editor o descargado) y decir qué tile toca a cada carácter:

```lince
fijo TILES = juego.hoja("tiles.png", 16)            # tiles de 16×16 (se ajustan al tamaño de la casilla)
juego.mapa.dibujar(NIVEL, {
    "#": [TILES, 0],                               # el tile 0
    ".": [TILES, 5],
    "~": [TILES, [8, 9, 10, 9]],                   # animado: agua (0,25 s cada cuadro)
    "S": [TILES, [12, 13], 0.1]                    # animado, 0,1 s cada cuadro
})
```

El aspecto de un carácter se puede cambiar en cualquier momento (una puerta que se abre, un
interruptor): es un diccionario normal. `09_mazmorra` hace su hoja con `sprite()`, sin archivos.

Ejemplos: `08_plataformas` (con gravedad y plataformas) y `09_mazmorra` (vista cenital con tiles,
fantasmas que te persiguen).

**Mapas de Tiled.** Los niveles también se pueden dibujar con [Tiled](https://www.mapeditor.org), el
editor de mapas gratuito más usado, y cargarlos tal cual:

```lince
fijo NIVEL = juego.mapa.tiled("niveles/uno.tmx")
para cada diccionario cosa en NIVEL["objetos"] {          # los objetos que pusiste en Tiled
    si cosa["tipo"] == "jugador" {
        yo["x"] = cosa["x"]
        yo["y"] = cosa["y"]
    }
}
# en cada fotograma:
juego.mapa.mover(NIVEL, yo)                            # choca con lo que es sólido
juego.mapa.dibujar_tiled(NIVEL, ["Fondo", "Suelo"])            # lo de detrás del personaje
juego.dibujar(personaje, yo["x"], yo["y"])
juego.mapa.dibujar_tiled(NIVEL, "Delante")                     # lo de delante
```

| Función | Qué hace |
|---|---|
| `mapa.tiled(ruta[, opciones])` | lee un mapa de Tiled: `.tmx` (lo que Tiled guarda por defecto) o `.tmj` (JSON), con sus tilesets dentro o aparte (`.tsx`, `.tsj`) y las capas en CSV o en base64 (sin comprimir, con zlib o con gzip). Devuelve un mapa como los de `mapa.crear()`, así que `mapa.mover`, `mapa.casilla`, `mapa.solido`, `mapa.buscar` y `mapa.camino` funcionan igual, con `"#"` en las casillas sólidas, `"="` en las plataformas y `"."` en las libres. Lleva además `"capas"` (los nombres de las capas que se dibujan), `"objetos"` (cada uno con `nombre`, `tipo`, `x`, `y`, `ancho`, `alto`, `rotacion`, `forma`: `"rectangulo"`, `"punto"`, `"elipse"`, `"poligono"`, `"linea"` o `"tile"`, `puntos` en los polígonos y las líneas, `capa` y `propiedades`; los que tienen imagen, también `tile` y `base`, el punto por donde pisan), `"tiles"` (por su número, el gid, cada tile de los tilesets con su `ancho`, su `alto` y sus `propiedades`; `nulo` en los números que no son de ningún tile), `"propiedades"` (las del mapa), `"isometrico"`, `"tile"` (el tamaño de una casilla al dibujarla) y `"dibujo"` (lo que ocupa dibujado). Opciones: `"solidos"` y `"plataformas"` (nombres de capas) y `"bordes"` (como en `mapa.crear()`). Se puede leer sin la ventana abierta (en una prueba): las imágenes se preparan al abrirla |
| `mapa.dibujar_tiled(mapa[, capas[, opciones]])` | dibuja las capas visibles, o las nombradas (un nombre o una lista), con la cámara, la opacidad, el desplazamiento y el paralaje de cada capa, los tiles volteados y girados y los tiles animados. Las capas de imagen también se dibujan. Opciones: `capa` (todo en esa capa), `ordenar` (cada tile en la capa `ordenar` más su profundidad, para pasar por delante y por detrás: ver abajo) y `transparente` (`{"punto": yo, "alto": 32, "alfa": 110}`: con `ordenar`, lo que está delante de esa cosa y le tapa el pecho o la cabeza, semitransparente; `alto` son los píxeles que mide en la pantalla) |
| `mapa.dibujar_objeto(mapa, objeto[, opciones])` · `mapa.dibujar_tile(mapa, tile, x, y[, opciones])` | un objeto de Tiled con imagen en su sitio · un tile del mapa con su base en el punto (x, y). Opciones: `capa`, `ordenar`, `alfa` (de 0, invisible, a 255: la casa que tapa al personaje, semitransparente) y `altura` (su nivel: se dibuja más arriba; `dibujar_objeto` pone sola la de la capa del objeto) |
| `mapa.a_dibujo(mapa, x, y[, altura])` · `mapa.a_mapa(mapa, x, y)` | dónde se dibuja un punto del mapa (en su nivel de altura: el que se dice, o el `"altura"` de la cosa) · el punto del mapa que se dibuja ahí (con el ratón: `mapa.a_mapa(mapa, juego.a_mundo(juego.raton()))`; con niveles, `[x, y, altura]`, el del nivel más alto que se ve ahí). En un mapa que no es isométrico y sin niveles no cambian nada. También aceptan `[x, y]` o una cosa (su centro) |
| `mapa.profundidad(mapa, x, y[, opciones])` | de 0 (al fondo) a casi 1 (delante): lo que se suma a la capa para que lo de delante tape lo de detrás. Opciones: `altura` (su nivel; si no, el `"altura"` de la cosa) y `ajuste` (−1, −2… un poco detrás de lo que está en el mismo sitio; 1, 2… un poco delante: la sombra, con −1, justo detrás del personaje) |
| `mapa.altura(mapa, x, y[, desde])` | el nivel de altura del suelo en ese punto (en una rampa, lo que ha subido: 0.5 a la mitad). Con suelo en varios niveles (debajo de una pasarela), el más cercano a `desde`; sin él, el más alto. Sin niveles, 0 |
| `mapa.tapa(mapa, objeto, cosa[, alto])` | ¿el objeto de Tiled (con imagen) está delante de la cosa y le tapa el pecho o la cabeza? `alto`: los píxeles que mide la cosa en la pantalla (32). Para dibujarlo semitransparente: `{"alfa": si juego.mapa.tapa(m, casa, yo) { 110 } sino { 255 }}` |
| `mapa.velocidad(mapa, dx, dy, rapidez)` | la velocidad `[vx, vy]` en el mapa para ir hacia `(dx, dy)` **en la pantalla** (lo que dan `juego.direccion` o la palanca): en un isométrico, arriba en el mando es arriba en la pantalla, no en diagonal sobre la rejilla. `rapidez`, en píxeles del mapa por segundo; la palanca a medias, más despacio |

Qué es sólido se dice en Tiled de tres maneras: una capa que se llama **Colisiones** (o Sólidos o
Paredes), una capa o un tile del tileset con la propiedad `solido` (lógica, verdadera), o la
opción `"solidos"`. Con la propiedad o la opción `plataforma`, se atraviesan desde abajo y se
pisan desde arriba. Una capa de colisiones se puede dejar oculta en Tiled: sirve para chocar y
no se dibuja. Lince entiende los mapas ortogonales (rejilla normal) con casillas cuadradas y los
isométricos (abajo), y los tilesets de una sola imagen (también con margen, separación y un color
transparente) y de **imágenes sueltas** (una por tile, cada una de su tamaño: casas, árboles). Las capas
pueden ir en CSV o en base64, sin comprimir o con zlib, gzip o zstd. Un mapa **infinito** se
convierte en uno normal que empieza en la casilla de más arriba a la izquierda que tiene algo; los
objetos se mueven lo mismo, así que siguen en su sitio. Los mapas
y lo que usan (tilesets e imágenes) van dentro del juego al hacer `lince compilar` o `lince
repartir`, como las imágenes.

**Mapas isométricos.** Con casillas en rombo (como 32 × 16), para pueblos y mazmorras vistos en
diagonal. Todo se piensa en la **rejilla lógica** del mapa, de casillas cuadradas del alto del
rombo: ahí están los objetos de Tiled, ahí se mueve el personaje (`x`, `y`, `vx`, `vy`) y ahí
trabajan `mapa.mover`, `mapa.camino`, `mapa.casilla_en` y `mapa.solido`, como en uno ortogonal.
Solo al dibujar se pasa al rombo, con `mapa.a_dibujo`. Para que el personaje pase por delante y por
detrás de árboles, vallas y casas, cada tile va a una capa según la fila de su base, y el
personaje a la suya:

```lince
fijo PUEBLO = juego.mapa.tiled("pueblo.tmx")
# en cada fotograma:
juego.mapa.mover(PUEBLO, yo)                                       # en la rejilla lógica
sea p = juego.mapa.a_dibujo(PUEBLO, yo)                            # dónde se ve
juego.camara(p[0] - 192, p[1] - 108)
juego.mapa.dibujar_tiled(PUEBLO, "suelo")                          # lo de abajo, sin más
juego.mapa.dibujar_tiled(PUEBLO, "piezas", {"ordenar": 1})         # cada tile en la capa 1 + su profundidad
juego.capa(1 + juego.mapa.profundidad(PUEBLO, yo))                 # y el personaje, en la suya
juego.dibujar(lince, p[0] - 8, p[1] - 16)
juego.capa(0)
```

Una pieza grande (una casa de 3 × 3 casillas) se ordena por el centro de su **huella**, no por
su esquina de delante: se dice con las propiedades `huella_columnas` y `huella_filas` del tile en
el tileset de Tiled. Así un personaje junto a su fachada queda delante, y uno detrás de ella, detrás.

`"ordenar"` y `mapa.profundidad` también sirven en un mapa ortogonal visto desde arriba (lo de
más abajo tapa lo de más arriba).

**Niveles de altura** (bancales, una pasarela, escaleras). Cada nivel es una capa de suelo en Tiled
con la propiedad `altura` (0 el suelo, 1 el primer bancal…, hasta 7) y su desplazamiento vertical
(`offsety`: en un isométrico, normalmente la mitad del alto de la casilla por nivel; lo que sube
cada nivel se toma de ahí). Las capas de objetos con `altura` dan esa `"altura"` a sus objetos. Un
mapa sin ninguna capa con `altura` funciona como siempre.
Con niveles:

- **Orden de dibujo**: con `"ordenar"`, lo de encima de un bancal queda delante de su bancal, lo
  que está delante de un bancal lo tapa, y lo de debajo de una pasarela queda detrás de ella. El
  personaje, en `1 + mapa.profundidad(mapa, yo)` con su `"altura"`, y dibujado con
  `mapa.a_dibujo(mapa, yo)`, que lo sube a su nivel.
- **Moverse**: `mapa.mover` apunta en la cosa su `"altura"` y solo la deja pisar el suelo de su
  nivel: no se cae por el borde de un bancal ni se mete en él desde abajo. En cada casilla se pisa
  el suelo más alto (lo de debajo de un bancal es tierra), salvo debajo de una **pasarela** (una
  capa con la propiedad `pasarela`: verdadero), por donde pasa lo que va por abajo. Para cambiar
  de nivel, una **rampa** o una escalera: un tile de suelo con la propiedad `rampa` (`"x+"`, `"x-"`,
  `"y+"` o `"y-"`: hacia dónde sube en la rejilla lógica), que lleva de su nivel al de encima.
  Una pared (una capa de colisiones o un tile sólido) en una capa con `altura` solo es pared en ese
  nivel; sin `altura`, en todos.
- `mapa.altura` dice el nivel en un punto, `mapa.a_mapa` el punto y el nivel de lo que se ve, y
  `mapa["niveles"]` (el más alto; 0 sin niveles) y `mapa["paso_altura"]` (lo que sube en la
  pantalla cada nivel) lo que tiene el mapa.

**Enemigos con cabeza.** Para lo que se mueve solo (enemigos, animales, compañeros): una «cosa»
es un diccionario con `x` e `y` (si tiene `ancho` y `alto`, se mide desde su centro) y `vx`,
`vy`, como las de `mapa.mover`. `pensar` le da **estados** con los nombres que quieras
(patrullar, perseguir, atacar, huir, dormir...) y las demás funciones dicen **hacia dónde
moverse**: devuelven una velocidad `[vx, vy]` que se mezcla con otras (`mezclar`) y se pone en la
cosa (`dirigir`). Todo es opcional y está escrito en Lince: se puede usar una parte suelta, o
copiarlo y hacer una versión propia.

```lince
fijo ESTADOS = {
    "patrullar": {
        "hacer": funcion(cualquiera g): cualquiera {
            juego.dirigir(g, juego.patrullar(g, RONDA, 70), 8)
            si juego.ve(g, yo, {"distancia": 200, "vision": 100, "mapa": NIVEL}) { devolver "perseguir" }
            devolver nulo
        }
    },
    "perseguir": {
        "entrar": funcion(cualquiera g): nulo { juego.reproducir(GRITO) },
        "hacer": funcion(cualquiera g): cualquiera {
            juego.dirigir(g, juego.seguir(g, yo, 110, {"mapa": NIVEL}), 8)
            si g["tiempo_estado"] > 5 { devolver "patrullar" }
            devolver nulo
        }
    }
}
# en cada fotograma:
juego.pensar(guardia, ESTADOS)
juego.mapa.mover(NIVEL, guardia)
```

| Función | Qué hace |
|---|---|
| `pensar(cosa, estados)` | hace lo de su estado en este fotograma. `estados` es `{nombre: {"hacer", "entrar", "salir"}}`, cada una una función que recibe la cosa: `"hacer"` en cada fotograma (si devuelve el nombre de otro estado, pasa a ese; `nulo`, sigue), `"entrar"` al empezar el estado y `"salir"` al dejarlo. Empieza en el primero. Deja en la cosa `"estado"`, `"estado_anterior"` y `"tiempo_estado"` (segundos en él) y devuelve el estado en que queda |
| `cambiar_estado(cosa, nombre)` | le cambia el estado desde fuera (un golpe, una alarma), en su siguiente `pensar` |
| `ve(cosa, objetivo[, opciones])` | ¿lo ve? Opciones: `distancia` (hasta dónde), `vision` (lo ancho que ve, en grados: 90, lo de delante; 360 por defecto), `mira` (hacia dónde mira, en grados: 0 a la derecha, 90 abajo; por defecto, hacia donde se mueve o se movió por última vez) y `mapa` (las paredes tapan) |
| `distancia(a, b)` | píxeles entre dos cosas (de centro a centro) o puntos |
| `seguir(cosa, objetivo, velocidad[, opciones])` | hacia el objetivo (una cosa o un punto), sin pasarse. Opciones: `frenar` (desde cuántos píxeles va más despacio para llegar suave) y `mapa` (va por el camino más corto sin atravesar paredes, también en diagonal) |
| `huir(cosa, de, velocidad[, opciones])` | alejarse. Opción: `lejos` (desde cuántos píxeles ya no huye) |
| `rodear(cosa, centro, radio, velocidad[, opciones])` | dar vueltas alrededor a esa distancia. Opción: `sentido` (1, como las agujas del reloj; −1) |
| `patrullar(cosa, puntos, velocidad[, opciones])` | de un punto de la lista al siguiente y vuelta a empezar. Opciones: `ida_y_vuelta` (volver por donde vino) y `espera` (segundos parada en cada uno). Guarda en la cosa `"punto"`: el índice al que va |
| `esquivar(cosa, obstáculos, velocidad[, opciones])` | apartarse de las paredes de un mapa o de una lista de cosas o puntos; más cuanto más cerca, y `[0, 0]` si no hay nada. Opción: `distancia` (50) |
| `en_grupo(cosa, grupo, velocidad[, opciones])` | moverse con los demás de la lista, como una bandada: `separar` (no chocarse), `juntar` (no alejarse) y `alinear` (ir hacia donde van), cada uno con su peso (1; 0 lo quita), y `vecinos` (a cuántos píxeles mira; 80) |
| `mezclar(movimientos[, máximo])` | suma movimientos `[vx, vy]` o `[[vx, vy], peso]`, sin pasar del máximo si se da |
| `dirigir(cosa, [vx, vy][, rapidez])` | pone esa velocidad en la cosa; con `rapidez`, poco a poco (como `acercar`), así gira y acelera con inercia |

Ejemplos: `1240_guardia` y `1250_bandada` en la página del módulo.

**Física sencilla.** Cosas que caen, rebotan, se empujan y chocan entre ellas y con un mapa:
cajas, pelotas, plataformas que se mueven y el propio personaje. Las que llevan `"gira"` (o
`"puntos"`) giran al chocar (ver **Física con giros**, abajo). Está escrita en Lince.

```lince
sea mundo = juego.fisica.mundo({"gravedad": 900, "mapa": NIVEL})
sea yo = juego.fisica.cuerpo(mundo, {"x": 40, "y": 300, "ancho": 22, "alto": 30, "friccion": 0})
sea caja = juego.fisica.cuerpo(mundo, {"x": 200, "y": 300, "ancho": 30, "alto": 30, "masa": 2})
sea pelota = juego.fisica.cuerpo(mundo, {"x": 300, "y": 50, "radio": 10, "rebote": 0.8})
juego.fisica.cuerpo(mundo, {"x": 400, "y": 200, "radio": 8, "sensor": verdadero, "gravedad": 0, "tipo": "moneda"})
# en cada fotograma:
yo["vx"] = juego.direccion("izquierda", "derecha") * 200
si juego.accion_pulsada("saltar") y yo["en_suelo"] { yo["vy"] = -500 }
juego.fisica.avanzar(mundo)
para cada diccionario t en juego.fisica.tocando(mundo, yo) {
    si t["tipo"] == "moneda" { juego.fisica.quitar(mundo, t) }
}
```

| Función | Qué hace |
|---|---|
| `fisica.mundo([opciones])` | un mundo: `gravedad` (900 hacia abajo, o `[x, y]`), `mapa` (un mapa de `mapa.crear()` o `mapa.tiled()` con el que chocar), `pasos` (cuántas veces por segundo se calcula, para que nada atraviese nada: 120, o 60 si hay cuerpos que giran o uniones) e `iteraciones` (8: cuántas veces se ajustan los choques de los cuerpos que giran en cada paso; más, pilas más quietas, pero más lento) |
| `fisica.cuerpo(mundo, datos)` | añade un cuerpo y lo devuelve: el mismo diccionario, con lo que falte puesto. `x`, `y` (la esquina), `ancho` y `alto`, o `radio` (un círculo); `vx`, `vy`; `masa` (1: el más pesado empuja más y lo empujan menos); `rebote` (0 a 1); `friccion` (0,5: cómo frena en el suelo); `gravedad` (1; 0 para que flote); `fijo` (no lo mueven ni la gravedad ni los choques: suelos, muros y, con `vx` o `vy`, plataformas y ascensores, que llevan lo que tengan encima); `sensor` (no choca, solo cuenta lo que toca: monedas, zonas). Puede llevar más datos tuyos (`"tipo": "caja"`) |
| `fisica.avanzar(mundo[, dt])` | mueve todo lo de un fotograma: gravedad, mapa y choques. Deja en cada cuerpo `en_suelo` (apoyado en el mapa o en otro cuerpo), y `techo` y `pared` si hay mapa |
| `fisica.tocando(mundo, cuerpo)` · `fisica.empujar(cuerpo, fx, fy[, punto])` · `fisica.quitar(mundo, cuerpo)` | los cuerpos que tocaba en el último `fisica.avanzar` · un golpe que cambia su velocidad según su masa (y, si gira y se da el `punto` `[x, y]` donde le dan, lo hace girar) · lo quita del mundo (y lo que lo unía a otros) |

Los cuerpos son diccionarios normales: para moverlos se cambian `vx` y `vy` (o `x` e `y`), y se
dibujan como cada uno quiera. `examples/13_fisica.lince` lo usa todo. Un círculo que no gira choca
con las cajas por su forma de verdad: en una esquina resbala, no se queda apoyado en el aire.

**Física con giros.** Un cuerpo con `"gira": verdadero` gira al chocar: vuelca, rueda, se apila y
cae de canto. Lleva `angulo` (en grados, el mismo de `dibujar`) y `vgiro` (grados por segundo), que
se pueden cambiar como `vx` y `vy`. Con `"puntos"` es un **polígono** convexo (sin entrantes; uno
con entrantes se hace con varios), de 3 a 16 puntos medidos desde su `x`, `y`; gira solo, salvo
con `"gira": falso`. Su `x`, `y` sigue siendo la esquina de la caja sin girar (el centro no se
mueve al girar), así que una imagen se dibuja con `juego.dibujar(imagen, c["x"], c["y"],
{"angulo": c["angulo"]})`. Los que no giran también chocan con estos (como si no pudieran girar),
y los fijos que giran (`"vgiro"`) son aspas y molinos.

```lince
sea rampa = juego.fisica.cuerpo(mundo, {"x": 0, "y": 200, "puntos": [[0, 0], [300, 100], [0, 100]], "fijo": verdadero})
sea caja = juego.fisica.cuerpo(mundo, {"x": 200, "y": 50, "ancho": 30, "alto": 30, "gira": verdadero})
sea rueda = juego.fisica.cuerpo(mundo, {"x": 20, "y": 150, "radio": 15, "gira": verdadero})
juego.fisica.bisagra(mundo, puerta, nulo, [300, 100])                    # la puerta gira clavada en ese punto
juego.fisica.cuerda(mundo, farol, [200, 0], {"largo": 80})               # cuelga del techo
```

| Función | Qué hace |
|---|---|
| `fisica.bisagra(mundo, a, b, punto)` | clava `a` y `b` por ese punto `[x, y]` del mundo y los deja girar alrededor de él: puertas, péndulos, ruedas, los eslabones de una cadena o las tablas de un puente. Con `b` nulo, `a` queda clavado al fondo. Lo unido por una bisagra no choca entre sí |
| `fisica.cuerda(mundo, a, b[, opciones])` | `a` y `b` no se pueden alejar más que el largo de la cuerda, pero sí acercarse. `b` es un cuerpo o un punto fijo `[x, y]`. Opciones: `largo` (lo que estén separados ahora), `en_a` y `en_b` (dónde se ata: `[x, y]` desde el centro, sin girar) y `rigida` (una barra: tampoco se acercan) |
| `fisica.quitar_union(mundo, union)` · `fisica.puntos_union(union)` | la quita (y lo que unía vuelve a chocar) · `[[x, y], [x, y]]`: por dónde dibujar la cuerda, o dónde está la bisagra |
| `fisica.centro(c)` · `fisica.puntos(c)` | `[x, y]` de su centro · su contorno en el mundo, ya girado (para `poligono()`) |
| `fisica.dibujar(c[, color[, opciones]])` | lo dibuja tal cual es, relleno y con el borde más oscuro (un círculo, con una raya para que se vea girar); opciones de `poligono` |

Se resuelve como Box2D Lite: en cada paso se buscan los puntos de contacto y se ajustan las
velocidades con impulsos, empezando por los del paso anterior, para que las pilas se queden quietas.
Está escrita en Lince: unas 20 cajas que giran caben de sobra en un fotograma (3 ms en un
ordenador normal); con muchas más, menos `iteraciones` o menos cuerpos que giran.

**Partículas.** Chispas, polvo, explosiones: `particulas(x, y[, opciones])` lanza un puñado y
`dibujar_particulas()` las mueve y las dibuja (llámala en cada fotograma, después de lo que deban
tapar; respeta la cámara y devuelve cuántas quedan). `quitar_particulas()` las quita todas.

```lince
juego.particulas(x, y, {"cantidad": 30, "color": [255, 200, 50], "velocidad": [50, 200], "gravedad": 400})
```

Opciones (todas opcionales; las que admiten `[mínimo, máximo]` toman un valor al azar en ese
rango para cada partícula): `cantidad` (20), `color` (blanco), `color_final` (el mismo
transparente: se desvanecen), `velocidad` en píxeles por segundo (`[60, 180]`), `direccion` en
grados (0 = derecha, −90 = arriba) y `apertura` (360: en todas direcciones), `vida` en segundos
(`[0.4, 0.8]`), `tamaño` (4) y `tamaño_final`, `gravedad` (0) y `mezcla` (`"sumar"`: brillan, como
las chispas de un golpe o la estela de una bola de energía; `"multiplicar"`: oscurecen lo de debajo,
como el humo, y al apagarse se aclaran en vez de volverse transparentes). Una opción mal escrita da error.

**Escenas.** Un nombre para cada parte del juego (portada, partida, fin...):

```lince
juego.cambiar_escena("portada")
mientras juego.abierto() {
    si juego.escena() == "portada" { portada() } sino { partida() }
    juego.presentar()
}
# dentro de portada(): si juego.tecla_pulsada("espacio") { juego.cambiar_escena("partida", 0.6) }
```

| Función | Qué hace |
|---|---|
| `cambiar_escena(nombre[, fundido])` | cambia de escena en el siguiente `presentar()` (así un fotograma no mezcla dos escenas; la primera empieza en el acto). Con `fundido` en segundos, la pantalla se oscurece, cambia y se aclara |
| `escena()` · `escena_nueva()` · `tiempo_escena()` | la escena actual · verdadero en su primer fotograma (para prepararla) · segundos desde que empezó |

En `matematica` hay además `distancia`, `angulo`, `interpolar`, `limitar`, `signo`, `radianes`,
`grados`, `semilla` (misma semilla, misma secuencia de `aleatorio`: partidas repetibles) y, para
vectores (listas `[x, y]`), `longitud(x, y)`, `normalizar(x, y)`, `vector(angulo, largo)` (el
contrario de `angulo`), `rotar(x, y, grados)` y `acercar(actual, objetivo, paso)` (avanza sin
pasarse: frenar, perseguir, cámaras suaves).

**Menús y diálogos.** Se manejan igual con teclado (flechas o WASD, entrar o espacio, escape), con
mando (cruceta o palanca, A, B) y con el ratón o el dedo (señalar y tocar), y se dibujan sin
moverse con la cámara. Están escritos en Lince.

```lince
# en cada fotograma de la portada:
sea eleccion = juego.menu(["Jugar", "Opciones", "Salir"])
si eleccion == "Jugar" { juego.cambiar_escena("partida", 0.6) }

# al hablar con alguien:
juego.dialogo([
    {"nombre": "Lince", "texto": "Llevo días viendo luces raras entre los árboles."},
    {"nombre": "Lince", "texto": "¿Me acompañas?", "respuestas": ["Sí", "No"]}
])
# y en la partida:
si no juego.dialogo_abierto() { ...mover al personaje... }
si juego.respuesta() == "Sí" { ... }
```

| Función | Qué hace |
|---|---|
| `menu(textos[, opciones])` | dibuja los textos para elegir, uno debajo de otro, y devuelve el elegido en el fotograma en que se elige; si no, `nulo`. Se llama en cada fotograma mientras se vea, y vuelve a la primera opción si deja de verse un rato. Opciones: `x`, `y` (el centro de la primera opción; por defecto, el menú centrado en la pantalla), `escala` (3), `fuente`, `color`, `color_elegido`, `separacion`, `atras` (lo que devuelve con escape o B, como `"Continuar"` en una pausa), `sonido_mover` y `sonido_elegir` |
| `dialogo(paginas[, opciones])` | abre una caja de diálogo abajo de la pantalla con el texto saliendo letra a letra. `paginas` es una página o una lista; una página es un texto o un diccionario con `texto`, `nombre` (quién habla, en una pestaña encima), `retrato` (una imagen a la izquierda, o `[hoja, cuadro]`: un cuadro de una hoja) y `respuestas` (textos para elegir). Aceptar (entrar, espacio, A o tocar) termina de escribir la página o pasa a la siguiente; una página que no cabe se parte sola. Opciones: `escala` (2), `fuente`, `color`, `fondo`, `borde`, `velocidad` (letras por segundo, 40), `lineas` (3), `arriba` (verdadero: la caja arriba; si no se dice, va arriba solo mientras se ve el mando de la pantalla táctil, que abajo la taparía) y `sonido` (suena con las letras) |
| `dialogo_abierto()` · `respuesta()` · `cerrar_dialogo()` | si hay un diálogo abierto (también en el fotograma en que se cierra, para que la tecla que lo cierra no lo vuelva a abrir) · la última respuesta elegida, o `nulo` · lo cierra |

El juego sigue viendo las teclas mientras hay un menú o un diálogo: lo normal es no mover al
personaje mientras `dialogo_abierto()`, como en el ejemplo. `examples/12_aventura.lince` lo usa todo.

**Pantalla de opciones.** `menu_opciones()` es la pantalla de opciones de cualquier juego, ya hecha:
el volumen de la música, los efectos y las voces, la pantalla completa (salvo en el móvil), los
controles (si hay acciones) y el idioma (si hay idiomas), más las opciones propias del juego. Se
maneja como los demás menús: arriba y abajo para elegir, izquierda y derecha (o aceptar) para
cambiar, atrás para salir; también con el ratón y el dedo. Lo que se cambia se aplica en el acto
y **se guarda solo**: la próxima vez que se abra el juego se vuelve a aplicar en el primer
fotograma, sin hacer nada.

```lince
fijo PROPIAS = [
    {"clave": "dificultad", "nombre": "Dificultad", "valores": ["Fácil", "Normal", "Difícil"], "inicial": "Normal"},
    {"clave": "ver_fps", "nombre": "Ver FPS", "inicial": falso},
    {"clave": "sensibilidad", "nombre": "Sensibilidad", "inicial": 5, "minimo": 1, "maximo": 10}
]
# en la escena de opciones, en cada fotograma:
si juego.menu_opciones({"propias": PROPIAS}) == "volver" { juego.cambiar_escena("portada") }
# y en el juego:
sea enemigos = si juego.opcion("dificultad", "Normal") == "Difícil" { 8 } sino { 5 }
```

| Función | Qué hace |
|---|---|
| `menu_opciones([opciones])` | la pantalla de opciones, en cada fotograma; devuelve `"volver"` al salir, y si no, `nulo`. Opciones: `propias` (las del juego: cada una con `clave`, `nombre` y `valores`, una lista para elegir; o un `inicial` lógico, sí o no; o un `inicial` numérico con `minimo`, `maximo` y `paso`), `mostrar` (cuáles de las de serie: `"musica"`, `"efectos"`, `"voces"`, `"pantalla_completa"`, `"controles"`, `"idioma"`, `"accesibilidad"`), `titulo`, `escala` (2; baja sola si no cabe), `fuente`, `color` y `color_elegido` |
| `opcion(clave[, defecto])` | lo que el jugador eligió en esa opción (las propias, o `"musica"`, `"efectos"`, `"voces"`, `"pantalla_completa"`, `"texto"`, `"daltonismo"`, `"temblor"`, `"destellos"` y `"subtitulos"`), o `defecto` si no la ha tocado nunca |

**Accesibilidad.** En `menu_opciones()` hay una entrada «Accesibilidad» con lo que ayuda a jugar a
más gente: el tamaño del texto, subtítulos de los sonidos, un filtro de color para daltonismo, y
quitar el temblor de la cámara y los destellos. Como el resto de las opciones, se guarda solo y se
aplica al abrir el juego; y no hay que hacer nada en el juego para que funcione, salvo poner
subtítulo a los sonidos que importan:

```lince
juego.reproducir(PUERTA, {"subtitulo": "Puerta", "lado": -1})     # sale «< Puerta» abajo, si los tiene puestos
```

| Función | Qué hace |
|---|---|
| `accesibilidad([opciones])` | cambia lo que se pida y devuelve cómo está todo: `texto` (1 normal; 1,5 o 2, todo el texto más grande: `texto`, `ancho_texto` y `medir_texto`, así que los menús siguen cabiendo), `daltonismo` (`"no"`, `"protanopia"`, `"deuteranopia"` o `"tritanopia"`: corrige los colores de todo lo que se ve para que se distingan los que esa persona confunde), `temblor` y `destellos` (falso: `temblor()` y el `"blanco"` de `dibujar` no hacen nada) y `subtitulos` |
| `reproducir(sonido, {"subtitulo": t})` | con los subtítulos puestos, `t` sale abajo mientras suena (al menos 1,5 segundos; los tres últimos), con una flecha si suena por un lado. Vale también en `reproducir_en` |

**Controles a gusto.** El jugador puede cambiar las teclas y los botones de cada acción:

```lince
# en una pantalla de opciones, en cada fotograma:
si juego.menu_controles() == "volver" { ...salir de las opciones... }
```

| Función | Qué hace |
|---|---|
| `menu_controles([opciones])` | enseña cada acción con sus teclas y sus botones; se elige una y se pulsa lo nuevo (Esc deja como estaba). Una tecla nueva sustituye a las teclas que tenía la acción, un botón de mando a sus botones y una dirección de la palanca a sus direcciones; si otra acción ya la usaba, se intercambian. Lo cambiado **se guarda solo** y se aplica solo la próxima vez que el juego defina esa acción con `definir_accion`, sin hacer nada más. Tiene «Restablecer» y «Volver»; devuelve `"volver"` al salir (también con Esc o B). Opciones: `acciones` (cuáles y en qué orden), `nombres` (`{acción: cómo se enseña}`), `escala` (2; baja sola si no cabe), `fuente`, `color` y `color_elegido` |
| `restablecer_controles()` | vuelven los controles que definió el juego |
| `entrada_pulsada()` | lo que se acaba de pulsar (tecla, botón del ratón, botón o dirección de la palanca de un mando), escrito como en `definir_accion` (`"espacio"`, `"mando:a"`, `"mando:izq_x-"`), o `nulo`: para hacer un menú de controles propio |

**Varios jugadores.** Cada mando es un jugador, y el teclado (con el ratón) otro. Se unen pulsando
un botón: con la pantalla hecha de `menu_jugadores()` o con `unirse()` en cada fotograma. Las
acciones se definen una vez, como siempre (`"mando:a"`), y con el número de jugador como último
argumento cada función mira solo lo suyo: las entradas `"mando:..."` pasan a ser de su mando, y las
de teclado y ratón solo cuentan para el jugador del teclado. Lince hace la copia de cada acción para
cada jugador y la rehace si el juego la vuelve a definir. Para un jugador que no está, nada está
pulsado. Con `pantalla_partida(n)` y la `zona` de `camara()`, cada uno ve su trozo de pantalla.

```lince
sea quienes = juego.menu_jugadores({"maximo": 2})       # en cada fotograma, hasta que no sea nulo
# ya jugando:
para cada diccionario j en juego.jugadores() {
    sea yo = personajes[j["numero"] - 1]
    yo["vx"] = juego.direccion("izquierda", "derecha", j["numero"]) * 200
    si juego.accion_pulsada("saltar", j["numero"]) y yo["en_suelo"] { yo["vy"] = -500 }
    si no j["conectado"] { pausa = verdadero }          # se le ha desconectado el mando
}
```

| Función | Qué hace |
|---|---|
| `menu_jugadores([opciones])` | la pantalla de «pulsa un botón para unirte», en cada fotograma: un hueco por jugador; A (o ENTRAR) une, B (o ESCAPE) quita al que lo pulsa e INICIO (o ENTRAR) empieza cuando hay al menos `minimo`. Devuelve `nulo` mientras espera, la lista de `jugadores()` al empezar, o `"volver"` con B o ESCAPE sin nadie unido. Opciones: las de `unirse`, `minimo` (1), `titulo`, `escala` (2; baja sola si no cabe), `fuente`, `color` y `color_elegido` |
| `unirse([opciones])` | para una pantalla propia, en cada fotograma: un mando (o el teclado) que pulse A o INICIO (ENTRAR o ESPACIO) y no sea de nadie se une como el siguiente jugador. Devuelve su número, o `nulo`. Opciones: `maximo` (4), `teclado` (verdadero: el teclado puede ser un jugador), `botones` y `teclas` |
| `jugadores()` | `[{"numero", "dispositivo" ("mando" o "teclado"), "mando" (1 a 4, o nulo), "conectado"}]`. Si se desconecta su mando, `conectado` es falso (para pausar) y, al volver a conectarlo, sigue siendo el mismo jugador |
| `quitar_jugador(n)` · `olvidar_jugadores()` | se va ese (los de detrás pasan a tener un número menos) · se van todos |
| `pantalla_partida(n[, opciones])` | las zonas `[x, y, ancho, alto]` para `n` jugadores (1 a 4): uno, toda; dos, una mitad cada uno (lado a lado, o una encima de otra con `"lado_a_lado": falso`); tres y cuatro, en cuartos |

**Idiomas.** Cada idioma del juego es un archivo `idiomas/<código>.txt` (`en.txt`, `fr.txt`...)
junto al juego, con una traducción por línea:

```
# idiomas/en.txt
idioma = English
Jugar = Play
Vidas: {} = Lives: {}
¿Seguro?\nSe perderá la partida = Sure?\nThe game will be lost
```

`traducir(texto)` da la traducción en el idioma elegido, o el texto tal cual si no la hay, así que
el juego se escribe en su idioma y se traduce poco a poco. Los `{}` se cambian por valores:
`traducir("Vidas: {}", vidas)`, `traducir("{} de {}", [a, b])`. `menu()`, `dialogo()` y
`menu_controles()` enseñan sus textos traducidos (`menu()` sigue devolviendo el texto original,
así que `si eleccion == "Jugar"` funciona en cualquier idioma).

| Función | Qué hace |
|---|---|
| `traducir(texto[, valores])` | el texto en el idioma elegido, con cada `{}` cambiado por un valor, en orden |
| `idioma(código)` · `idioma()` | elige el idioma (`""`: los textos como están escritos) / dice el que hay, o `nulo` |
| `idiomas()` | `{código: nombre}` de los archivos de `idiomas/` (el nombre es su línea `idioma = ...`) |
| `menu_idiomas([opciones])` | un menú con los idiomas por su nombre y «Volver»: elegir uno lo pone y lo guarda para la próxima vez. Devuelve el código elegido, `"volver"` o `nulo`, como `menu_controles()`. Opciones: las de `menu()` |

El idioma se elige solo la primera vez que hace falta: el que eligió el jugador con
`menu_idiomas()` o, si no, el del sistema si el juego lo tiene. Pon también un archivo para el
idioma en que está escrito el juego, aunque solo tenga su nombre (`idioma = Español`), para que
salga en el menú. La carpeta `idiomas` va dentro del juego al hacer `lince compilar` o `lince
repartir`. Está escrito en Lince.

**Partidas guardadas.** Récords, opciones y avances que siguen ahí al volver a abrir el juego:

```lince
sea opciones = juego.cargar_partida("opciones", {"musica": 0.8, "idioma": "es"})
sea partida = juego.cargar_partida("partida")           # nulo si no hay nada guardado
juego.guardar_partida("partida", {"nivel": 3, "vidas": 2, "llaves": ["roja"]})
juego.olvidar_partida("partida")                         # empezar de cero
```

| Función | Qué hace |
|---|---|
| `guardar_partida(nombre, datos)` | guarda `datos` (números, textos, lógicos, nulo, listas y diccionarios) con ese nombre; lo de antes con el mismo nombre se cambia. Si el juego se cierra a medias, lo guardado antes sigue entero |
| `cargar_partida(nombre[, por_defecto])` | lo guardado con ese nombre, o `por_defecto` (`nulo` si no se da) si no hay nada. Si los dos son diccionarios, lo que falte en lo guardado se toma de `por_defecto`: así una opción nueva de una versión posterior del juego tiene valor desde el principio |
| `olvidar_partida(nombre)` | borra lo guardado; verdadero si había algo |
| `carpeta_guardado()` | la carpeta donde se guarda |

Cada nombre es un archivo JSON en una carpeta del usuario para cada juego, que se llama como el programa
(`serpiente.lince` → `serpiente`): `~/.local/share/lince/serpiente/` en Linux,
`%APPDATA%\Lince\serpiente\` en Windows, `~/Library/Application Support/Lince/serpiente/` en Mac, la
carpeta privada de la app en Android y el propio navegador en la web. No hay que pensar en rutas. Un juego
hecho con `lince repartir` usa la del nombre que se le dio (`--nombre "La Piedra"` → `la-piedra`), para que
dos juegos que se llamen `juego.lince` no compartan partidas.
Los nombres no llevan `/ \ : * ? " < > |` ni empiezan por punto. `LINCE_JUEGO_GUARDADO` cambia la
carpeta (para las pruebas).

**Recarga en caliente.** Con `lince juego.lince` el juego se vigila mientras corre: al guardar el
programa (o un archivo que importa) se vuelve a ejecutar con el código nuevo **sin cerrar la
ventana**, y las imágenes y sonidos cargados que cambien se recargan solos.

- Las variables `sea` del nivel superior **conservan su valor** (el jugador sigue donde estaba);
  las constantes `fijo`, las funciones y las clases salen del código nuevo, y los objetos
  conservados pasan a usar la clase nueva. Para que un cambio de valor se note al guardar
  (gravedad, colores, un sprite), decláralo con `fijo`.
- `juego.recargado()` es verdadero cuando el programa se ha recargado así; sirve para no
  reiniciar la partida: `si no juego.recargado() { empezar() }`.
- **F5** lo vuelve a empezar desde cero, sin conservar nada.
- Si lo guardado tiene un error de sintaxis, el juego sigue con el código anterior y el error
  sale abajo, en la ventana. Si el programa se para por un error, el error ocupa la ventana
  hasta que se guarde el arreglo.

Los ejecutables de `lince compilar` no se recargan.

Las imágenes y los sonidos se leen también desde dentro de un ejecutable de `lince compilar`
o `lince repartir`: los que el código nombra con su ruta (`"img/lince.png"`) van dentro solos.

Los colores son `[r, g, b]`, `[r, g, b, a]` (0–255) o texto `"#rrggbb"` / `"#rrggbbaa"`; si
se omite es blanco. Teclas: `"a"`–`"z"`, `"0"`–`"9"`, `"arriba"`, `"abajo"`, `"izquierda"`,
`"derecha"`, `"espacio"`, `"entrar"`, `"escape"`, `"borrar"`, `"tab"`, `"mayus"`, `"ctrl"`,
`"alt"`, `"f1"`–`"f12"` (y los nombres de SDL). Los fallos son de tipo `ErrorJuego`
(sin SDL2, sin pantalla) o `Error`. Ejemplos completos: los nueve minijuegos de `examples/`.

Para pruebas automáticas (sin pantalla, con `SDL_VIDEODRIVER=dummy`): `LINCE_JUEGO_FOTOGRAMAS=N`
cierra el juego tras N fotogramas de 1/60 s; `LINCE_JUEGO_PULSAR=espacio,derecha` y
`LINCE_JUEGO_CLIC=x,y` pulsan en los fotogramas impares; `LINCE_JUEGO_GUION=30:derecha:20,50:z`
mantiene derecha desde el fotograma 30 durante 20 y pulsa z en el 50 (un guion de teclas, para
probar combos); también con botones y ejes de un mando (`5:mando2:a:1`, `30:mando1:izq_x+:20`), que
cuenta como conectado: para probar varios jugadores sin mandos; `LINCE_JUEGO_ESCRIBIR=texto` teclea
(`<` borra); `LINCE_JUEGO_CAPTURA=ruta.bmp` guarda el último fotograma y
`LINCE_JUEGO_FOTOS=carpeta` todos; `LINCE_JUEGO_AUDIO=ruta.wav` guarda el sonido sincronizado con
esos fotogramas (para hacer un vídeo con sonido) y `LINCE_JUEGO_SEMILLA=n` hace las partidas repetibles.

Dos más, que sirven también con ventana de verdad (para un editor o IDE): `LINCE_JUEGO_ESCENA=nombre`
hace que el juego **empiece en esa escena**, como si lo primero que hiciera fuera
`juego.cambiar_escena("nombre")` sin fundido: la primera `cambiar_escena()` del propio programa (la que
lleva a la escena de siempre) se salta, y las demás van como siempre; así se prueba una escena sin
recorrer el juego. Y `LINCE_JUEGO_GRABAR_GUION=ruta.txt` **apunta las teclas que se pulsan mientras se
juega**, con el mismo formato de `LINCE_JUEGO_GUION` (`10:espacio:5,30:derecha:20`, una línea): lo
grabado se reproduce tal cual con `LINCE_JUEGO_GUION="$(cat ruta.txt)"`. El botón izquierdo del
ratón (o el dedo) se apunta como `toque` si no se movió y como `deslizar` si se movió (en línea recta,
de donde bajó a donde subió). Esc y F5 no se apuntan; el archivo se reescribe cada vez que se suelta
una tecla y al cerrar.

### `bytes`

Datos binarios: leer y escribir archivos byte a byte (formatos de imagen, niveles
guardados en binario, partidas...). Unos bytes se usan como una lista de números de 0 a
255: `b[i]`, `b[i] = 0xff`, `b.longitud()`, `para cada numero x en b`, `==` compara el
contenido y `x es bytes` dice si lo son. `escribir(b)` los muestra en hexadecimal.

```lince
importar "bytes"
sea b = bytes.leer("imagen.bmp")
si b.parte(0, 2).a_texto() == "BM" {
    escribir("ancho: " + b.leer_u32(18) + ", alto: " + b.leer_u32(22))
}
```

| Función o método | Qué hace |
|---|---|
| `bytes.crear(n[, valor])` · `bytes.desde_lista([1, 2])` · `bytes.desde_texto(t)` | bytes nuevos (a 0 o a `valor`) · desde una lista · los de un texto en UTF-8 |
| `bytes.leer(ruta)` · `bytes.guardar(ruta, b)` | el archivo entero (también desde dentro de un ejecutable de `lince compilar`) · escribe el archivo |
| `bytes.unir([b1, b2, ...])` | unos detrás de otros |
| `b.agregar(n)` · `b.parte(desde[, hasta])` · `b.a_lista()` · `b.a_texto()` | añade uno al final · copia de un trozo (los negativos cuentan desde el final) · lista de números · texto (UTF-8) |
| `b.leer_u8(pos)` · `leer_i8` · `leer_u16` · `leer_i16` · `leer_u32` · `leer_i32` | entero sin signo (`u`) o con signo (`i`) de 1, 2 o 4 bytes en esa posición. Por defecto el byte de menos valor va primero (como en WAV y BMP); con un último argumento `verdadero`, el de más valor (como en PNG): `b.leer_u32(16, verdadero)` |
| `b.escribir_u8(pos, valor)` · ... · `b.escribir_i32(pos, valor[, verdadero])` | lo mismo para escribir; da error si el valor no cabe |

### `bits`

Operaciones bit a bit sobre enteros de 32 bits (de 0 a 4294967295; los negativos se
toman en complemento a dos). Los operadores de otros lenguajes (`&`, `|`, `^`, `<<`...)
aquí son funciones con nombre:

| Función | Qué hace | Equivale a |
|---|---|---|
| `ambos(a, b)` · `alguno(a, b)` · `solo_uno(a, b)` | 1 donde los dos tienen 1 · donde alguno · donde solo uno | AND `&` · OR `\|` · XOR `^` |
| `invertir(a)` | cambia todos los bits | NOT `~` |
| `izquierda(a, n)` · `derecha(a, n)` | desplaza `n` bits | `<<` · `>>` |
| `leer(a, pos)` · `poner(a, pos, 0 o 1)` | un bit (0 es el de menos valor) · el número con ese bit cambiado | |
| `contar(a)` | cuántos bits valen 1 | |
| `hex(a[, cifras])` · `binario(a[, cifras])` | como texto: `bits.hex(255)` → `"ff"`, `bits.binario(5, 8)` → `"00000101"` | |
| `de_hex(t)` · `de_binario(t)` | del texto al número | |

```lince
importar "bits"
fijo SALTA = 0b0001
fijo DISPARA = 0b0010
sea estado = bits.alguno(SALTA, DISPARA)          # 0b0011
si bits.ambos(estado, DISPARA) != 0 { escribir("dispara") }
```

### `pruebas`

```lince
importar "pruebas"
pruebas.suite("suma")                          # título de un grupo
pruebas.afirmar("2+2 es 4", 2 + 2 == 4)        # condición verdadera
pruebas.igual("listas", [1, 2], [1, 2])        # compara valores (listas y diccionarios incluidos)
pruebas.lanza("divide por 0", funcion(): nulo { sea x = 1 / 0 })  # la función debe dar error
pruebas.resumen()                              # total; sale con código 1 si algo falló
```

Con los archivos de pruebas llamados `prueba_algo.lince`, `lince probar` los ejecuta todos y dice
qué parte del código recorren (ver [Pruebas y cobertura](#pruebas-y-cobertura-lince-probar)).

---

## Importar archivos y paquetes

```lince
importar "matematica"           # módulo estándar
importar "./utilidades"         # archivo local relativo
importar "paquete:mi-paquete"   # paquete instalado
```

Un archivo local se busca **junto al archivo que lo importa**, no en el
directorio desde el que se lanza el programa. Así una librería se puede
repartir en varios archivos y usarse desde cualquier sitio:

```
lib/colisiones.lince      importar "./rectangulos"   → lib/rectangulos.lince
app/juego.lince           importar "../lib/colisiones"
```

Importar dos veces el mismo archivo no hace nada la segunda vez, así que dos
librerías pueden depender de una tercera sin que se cargue dos veces.

Lo importado se define en el ámbito actual. Como un nombre no se puede
definir dos veces, dos librerías que compartan el nombre de una función dan
error en lugar de pisarse en silencio.

### Con espacio de nombres: `como`

```lince
importar "./colisiones" como col
importar "./geometria"  como geo

escribir(col.colisionan(a, b))
escribir(geo.PI)
```

Con `como`, el archivo se ejecuta en su propio ámbito y lo que define se
alcanza sólo a través del alias: nada se vuelca donde se importa. Así dos
librerías pueden tener funciones del mismo nombre sin estorbarse, y se ve de
un vistazo de dónde sale cada cosa.

Las funciones de la librería se ven entre ellas y leen sus propias
constantes, porque comparten ese ámbito. El alias ocupa un nombre como
cualquier otra definición, así que repetirlo da error.

Un archivo importado con `como` es **un solo módulo en todo el programa**: corre
una vez, y si otro archivo lo importa también (con ese u otro alias), ve el
mismo, con su mismo estado. Sus variables se leen con su valor de ahora
(`partida.puntos` después de `partida.sumar(10)`) y sus funciones se llaman
como cualquier otra, también sin los parámetros que tienen valor por defecto.

`como` no es palabra reservada: se reconoce sólo después de un `importar`, y
sigue valiendo como nombre de variable o de parámetro.

Las clases de la librería se instancian a través del alias
(`geo.Punto(1, 2)`), y el objeto que sale se usa como cualquier otro.

El alias vale también donde se espera un *tipo*: `x es geo.Punto`,
`clase Mia extiende geo.Punto`, `implementa geo.Forma`, un parámetro
`geo.Punto p` o una variable `sea geo.Punto p = ...`.

---

## Gestor de paquetes

```bash
lince instalar https://github.com/usuario/paquete
lince instalar https://ejemplo.com/utilidades.lince
lince desinstalar nombre-paquete
lince listar
lince ayuda
```

Los paquetes se instalan en `~/.lince/paquetes/`.

### Con la versión fija: `lince.paquetes`

Con una versión, el paquete es del juego y no de todos:

```bash
lince instalar https://github.com/usuario/estrellas@v1.2   # una etiqueta, una rama o un commit
lince instalar                                             # en otro ordenador: los de lince.paquetes
```

Se baja a la carpeta `paquetes/` del juego y se apunta en `lince.paquetes` (en la carpeta donde se
ejecuta), con su versión, de dónde viene y su huella (SHA-256):

```
# nombre  versión  origen  huella (SHA-256)  permisos
estrellas  v1.2  https://github.com/usuario/estrellas  018569e24204…  ninguno
```

`lince instalar` sin nada más baja exactamente lo que dice ese archivo; si lo que llega no tiene la
misma huella (el autor cambió esa versión), no lo instala y lo dice. Para cambiar de versión se
instala otra vez con la nueva. Si hay un `lince.paquetes` en la carpeta, `lince instalar <url>`
también instala para el juego (con la versión que ya tenía apuntada, o la rama `main`). `lince
listar` enseña también los del juego, y `lince desinstalar` los quita de los dos sitios.

### Permisos de los paquetes

Un paquete es código de otra persona, y al importarlo puede hacer lo mismo que el juego. Antes de
instalarlo, `lince instalar` mira su código sin ejecutarlo y dice qué puede tocar fuera del juego y en
qué línea:

```
   ⚠️  Este paquete puede:
      - ejecutar programas de tu ordenador   (línea 12: sistema.ejecutar)
      - leer, escribir o borrar archivos   (línea 20: archivos.escribir)

¿Instalar? [s/N]
```

| Permiso | Lo pide |
|---|---|
| `programas` | `sistema.ejecutar`, `sistema.proceso` y `juego.jugar` |
| `archivos` | el módulo `archivos`, `bytes.leer` y `bytes.escribir`, y `captura`, `guardar_imagen`, `guardar_sonido` e `igual_que_antes` de `juego` |
| `entorno` | `sistema.entorno` y `sistema.establecer_entorno` |
| `anuncios` · `compras` · `red` | esos módulos |

Si el paquete usa un módulo de una forma que no se puede seguir (lo guarda en una variable, lo pasa a
una función), cuenta como si pidiera todo lo de ese módulo. Lo aceptado se apunta en `lince.paquetes`,
detrás de la huella; `lince instalar` sin nada no pone un paquete que pida más, y `lince listar` lo
enseña. Es para decidir con conocimiento, **no una jaula**: una vez instalado, nada le impide hacer lo
que pide su código. Si un paquete importa otro, lo dice, pero cada uno se mira por separado.

`importar "paquete:nombre"` busca primero en la carpeta `paquetes/` que hay junto al programa, luego
en la de la carpeta de trabajo y luego en `~/.lince/paquetes/`.

---

## Ejecutables (`lince compilar`)

```bash
lince compilar programa.lince           # genera ./programa
lince compilar programa.lince -o nombre # nombre personalizado
```

Crea un único ejecutable autónomo: una copia del intérprete de Lince con el
programa y todos los archivos que importa metidos dentro (`importar "./x"`, con
o sin `como`, y `importar "paquete:x"`). En la máquina de destino no hace falta
instalar Lince, ni `gcc`, ni llevar los archivos originales. Los argumentos que
se le pasan al ejecutable llegan al programa con `argumentos()`.

Como el ejecutable lleva el mismo intérprete, soporta el **100 % del lenguaje**
(POO completa, `es`, generadores, todos los módulos...) y se
comporta exactamente igual que `lince programa.lince`. Compilar es instantáneo.

Las imágenes y los sonidos (`.png`, `.jpg`, `.bmp`, `.gif`, `.tga`, `.wav`, `.ogg`) que
el código nombra con un texto (`juego.imagen("img/lince.png")`) van dentro solos; si
alguno no existe al compilar, avisa con un ⚠. Lo demás (niveles, rutas que se construyen
al ejecutar como `"nivel" + n + ".txt"`) se incluye con `--incluir`, que se puede repetir
y acepta archivos o carpetas:

```bash
lince compilar juego.lince -o mi_juego --incluir niveles --incluir datos/semilla.json
```

Con eso `archivos.leer("niveles/uno.json")` lee del propio ejecutable, con la
ruta relativa tal como se indicó.

Notas:
- SDL2 (que usa `juego`) sigue haciendo falta en la máquina donde se ejecute:
  `lince repartir` (abajo) la lleva junto al juego.
- Un `.txt` o `.json` no se incluye solo, aunque el código lo nombre: puede ser un
  archivo que el juego escribe (récords) y la copia de dentro taparía la del disco.
- Un `importar` que no se puede resolver al compilar avisa con un ⚠ y el
  ejecutable fallará al llegar a esa línea, como lo haría el intérprete.
- Si el nombre de un dibujo o un sonido se monta al jugar (`"arte/{quien}.png"` o `"arte/" + quien + ".png"`),
  van dentro todos los de esa carpeta que empiezan y acaban igual.
- Los archivos se leen al compilar: si cambian después, hay que volver a compilar.

### Compartir un juego (`lince repartir`)

```bash
lince repartir juego.lince                             # para este sistema
lince repartir juego.lince --nombre "La piedra del lince" --icono icono.png
lince repartir juego.lince --para windows              # el de Windows, desde Linux (o al revés)
lince repartir juego.lince --para mac                  # una .app para Mac, desde cualquier sistema
lince repartir juego.lince --para web                  # para el navegador
lince repartir juego.lince --steam 480                 # listo para subirlo a Steam
lince repartir juego.lince -o carpeta --incluir niveles
```

Prepara un juego para pasárselo a alguien, con su **nombre** (`--nombre`; si no, el del archivo
sin los números del principio) y su **icono** (`--icono`, una imagen cualquiera, mejor cuadrada y
de 256×256 o más; si no se dice, `icono.png` junto al juego si lo hay). Hace dos cosas:

- **Una carpeta y su `.zip`** (`juego-windows` o `juego-linux`): el ejecutable (como el de
  `lince compilar`, con sus imágenes y sonidos dentro), SDL2 y un `LEEME.txt`. Quien la recibe la
  descomprime y juega. El `.zip` lleva el `.itch.toml` que espera [itch.io](https://itch.io), así
  que se sube tal cual (también con su programa, `butler push juego-windows.zip usuario/juego:windows`).
- **Todo en un solo archivo**:
  - En **Windows**, el instalador `juego-instalar.exe`: con doble clic, pregunta y se instala solo
    para quien lo abre, sin pedir permiso de administrador, en `%LOCALAPPDATA%\Programs`, con su
    acceso en el menú Inicio (y en el escritorio, si se quiere). Se desinstala desde Configuración
    → Aplicaciones, como cualquier programa; las partidas guardadas se quedan.
  - En **Linux**, `juego.x86_64`: lleva SDL2 dentro (la usa si el sistema no tiene la suya), así
    que funciona con doble clic en casi cualquier Linux. La primera vez pregunta si ponerse en el
    **menú de aplicaciones**, con su icono (se copia a `~/.local/share/lince-juegos`);
    `juego.x86_64 --desinstalar` lo quita.

En Windows, el ejecutable lleva el icono del juego y no abre una consola, y la ventana del juego
lleva el icono en los dos sistemas.

**Para Mac.** `--para mac` hace `juego-mac.zip` con una `.app` que lleva SDL2 dentro y vale para los Mac con
Intel y con Apple (macOS 11 o más nuevo). Se puede hacer desde Linux o Windows. La primera vez, macOS pide
confirmar que se abra (el `LEEME.txt` dice cómo): ese aviso solo se quita firmando la app con una cuenta de
desarrollador de Apple, que es de pago.

**Para otro sistema.** Con `--para windows`, `--para linux` o `--para mac` desde otro, hace
falta el Lince de ese sistema de la misma versión: lo que hay en su descarga
(`lince-<versión>-windows.zip` o `lince-<versión>-linux.tar.gz`), descomprimido en `~/.lince/windows` o
`~/.lince/linux`, en una carpeta `lince-windows` o `lince-linux` junto a este `lince`, o donde diga
`LINCE_WINDOWS` o `LINCE_LINUX`. El de Mac (`lince-mac`, `LINCE_MAC`) ya viene con las descargas de Linux y
Windows. El juego no se compila: se pega al Lince de ese sistema, así que no hace falta nada más.

### La web

`lince repartir juego.lince --para web` hace el juego para jugarlo en el navegador, en el ordenador o en el
móvil, sin instalar nada:

- **`juego-web.zip`**, para subirlo a itch.io (con «This file will be played in the browser» marcado), y la
  carpeta `juego-web`, para ponerla en cualquier web.
- **`juego.html`**, el juego entero en un solo archivo: se abre con doble clic y se puede enviar.

Es el mismo Lince, compilado para el navegador (WebAssembly): la carpeta `lince-web`, que viene con cada
versión junto a `lince` (se busca también en `~/.lince/web` y donde diga `LINCE_WEB`). El juego se escribe
igual; lo que cambia allí:

- Las partidas se guardan en el navegador de cada jugador. Si borra los datos de navegación, se pierden.
- El sonido empieza con el primer clic, tecla o toque: es una norma de los navegadores. `pantalla_completa()`
  también espera a que se pulse algo.
- En el móvil sale el teclado cuando el juego pide texto (`editar()`).
- No están `red`, `sistema.ejecutar()`, la inclinación ni los archivos del ordenador, y va entre dos y cuatro
  veces más despacio que fuera del navegador.
- Las llamadas anidadas llegan a unas 250 o 500 según la función (fuera, siempre 500): más da `ErrorRecursion`.

### Steam

`lince repartir juego.lince --nombre "Mi juego" --steam 480` (con `--para` para cada sistema) hace lo de
siempre y además, con el número del juego en Steam (App ID):

- Pone junto al juego la biblioteca de Steamworks, que usa el módulo `steam`. Se busca en el SDK, que se
  descarga de [Steamworks](https://partner.steamgames.com) con una cuenta de desarrollador y se descomprime en
  `~/.lince/steam` (o donde diga `LINCE_STEAMWORKS`).
- Escribe `juego-steam.vdf`, lo que pide `steamcmd` para subirlo, con todos los sistemas que estén repartidos.
- Escribe `juego-steam.txt`, con lo que hay que poner en la web de Steam paso a paso: los almacenes, qué se
  abre en cada sistema, las partidas en la nube y los logros que da el código.

### Android

`lince repartir juego.lince --android [-o juego.apk] [--nombre "Mi juego"] [--id org.lince.mijuego] [--version 1]`
hace un `.apk` para instalar el juego en un móvil Android (64 bits, Android 7.0 o más nuevo) sin
instalar nada más: parte de la plantilla `lince-android.apk` (junto al ejecutable, en `~/.lince/`
o en `LINCE_ANDROID_PLANTILLA`), le mete el juego y lo firma con una llave que se crea la primera
vez en `~/.lince/android-llave.txt` (guárdala: las actualizaciones de un juego tienen que ir
firmadas con la misma). Ver [`android/LEEME.md`](android/LEEME.md); allí está también
`android/construir.sh`, que hace el `.apk` o la plantilla con Java, el SDK y el NDK de Android. En el móvil el juego ocupa la pantalla
(de lado si es más ancho que alto), se controla con `toques()` y con botones `"pantalla:..."`
en las acciones, el botón «atrás» cuenta como Esc (abre la pausa, vuelve en un menú o sale, según
lo que haga el juego con Esc) y lo que escribe va a su carpeta privada.
`examples/11_movil.lince` sirve para probarlo.

`lince repartir juego.lince --aab [--nombre ...] [--id ...] [--version N] [--version-nombre "1.0"]`
hace en su lugar el `.aab` que pide Google Play, firmado con la misma llave (que hace de llave de
subida), y la carpeta `juego-google-play/` con lo que pide la ficha de la tienda: el icono de
512 × 512, el gráfico destacado de 1024 × 500, capturas del juego jugando solo (en los fotogramas
de `--capturas 60,180,300`, con `--guion "30:espacio"` pulsado, como en `juego.jugar`), el
certificado de la llave de subida y un `LEEME.txt` con lo demás que pregunta Play Console. Cada
`.aab` que se sube lleva un `--version` más alto que el anterior; `--version-nombre` es lo que ve
el jugador. El icono del juego (`--icono`, o `icono.png` junto al juego) va en el `.apk` y en el
`.aab`. El juego apunta a Android 16 (API 36) y sus bibliotecas sirven con páginas de memoria de
16 KB, como pide Google Play.

`lince compilar juego.lince --datos -o juego.paq` empaqueta solo el programa y sus archivos,
sin el intérprete: es lo que va dentro del `.apk`.

### Rendimiento

El ejecutable va a la velocidad del intérprete. Mediciones con los programas de
`bench/` (`make bench`), en segundos: `fib(30)` 0,28 · bucle de 5 millones de
iteraciones 0,35 · diccionario de 50.000 claves 0,03 · 576.000 píxeles con
cuentas 0,3. Una vuelta de bucle cuesta unos 30 ns; una llamada a función,
unos 70.

---

## Avisos sin ejecutar (`lince comprobar`)

`lince comprobar programa.lince` mira que el programa esté bien escrito sin ejecutarlo, y avisa de
lo que casi seguro es un descuido. El editor (con `lince lsp`) enseña lo mismo mientras se escribe,
subrayado en amarillo. Son avisos, no errores: el programa se ejecuta igual.

Es un **error** (y sale con 1) lo que impide que arranque: la sintaxis, también la de los archivos que
importa y los que importan ellos, y un `importar` que no encuentra lo que busca. Con avisos sale con 0,
salvo con `--estricto`:

```bash
lince comprobar juego.lince              # los errores impiden arrancar; los avisos, no
lince comprobar --estricto juego.lince   # sale con 1 si hay algún aviso (para la CI o una IA)
lince comprobar --json juego.lince       # lo mismo, para que lo lea otro programa
lince comprobar faro.historia            # el guion de una novela visual (módulo historia)
```

Con `--json` escribe `{"archivo", "ok", "errores", "avisos", "problemas"}`. Cada problema lleva `tipo`
(`"error"` o `"aviso"`), `archivo`, `linea` y `mensaje`, y los de sintaxis también `columna` (desde 1) y
`ancho`. De los archivos importados solo se mira la sintaxis: para ver sus avisos se comprueban aparte.

```
⚠️  Aviso en línea 12: No hay nada llamado 'vda'. ¿Querías decir 'vida'?
```

| Avisa de | Ejemplo |
|---|---|
| un nombre que no existe (con el parecido, si hay uno) | `escribir(puntoss)` |
| algo que se usa antes de la línea que lo define | `saludar()` arriba de `funcion saludar()` |
| una variable que se define y no se usa (salvo si empieza por `_`) | `sea sobra = 2` dentro de una función |
| código que no se ejecuta nunca | lo que va detrás de `devolver`, `lanzar`, `romper` o `continuar` |
| un valor del tipo equivocado | `sea numero vida = "tres"`, `vida = "mucha"`, `devolver "x"` en una función `: numero` |
| una llamada con los argumentos que no son | `mover(1, 2, 3)` si `mover` tiene dos parámetros; un texto donde va un `numero` |
| un campo o método que la clase no tiene | `jugador.saltr()` |
| algo que un módulo, un alias o una enumeración no tiene | `juego.dibujarr(...)`, `geo.Puntoo`, `Estado.Volando` |
| darle otro valor a un `fijo` | `MAX = 4` |
| una clase o interfaz que no existe donde va un tipo | `funcion f(Jugadr j)` |

El tipo de una expresión solo se conoce cuando no hay duda (un literal, una variable o un
parámetro con tipo, lo que devuelve una función con tipo, `Clase(...)`); si no se sabe, no se
avisa. Los miembros de una clase se comprueban si la clase y sus antecesoras están en el mismo
archivo, y cuentan también los campos que se crean con `objeto.campo = ...` en cualquier sitio.

---

## La guía (`lince guia`)

```bash
lince guia                   # cómo se programa en Lince: corta, para quien ya sabe programar (o una IA)
lince guia temas             # los temas de esta especificación
lince guia tareas            # un tema entero
lince guia juego             # las funciones de un módulo
lince guia juego.colision    # una función
```

Va dentro de Lince: sin internet y siempre la de la versión instalada. `lince nuevo` deja además en la
carpeta del juego un `AGENTS.md`, que es lo primero que leen los asistentes de IA: les dice que lean la
guía y cómo comprobar lo que hacen.

---

## De la 1.x a la 2.0 (`lince migrar`)

La 2.0 es una limpieza, no un lenguaje nuevo: algunas cosas cambiaron de nombre o de forma, y lo
duplicado se quedó en una sola manera (lo decidido está en `PROPUESTA_2.0.md`). El código de la
1.x que usa lo de antes no se queda a medias sin saber por qué:

- **Al ejecutar**, lo quitado da un error que dice cómo es ahora: `Esto es de la 1.x, y en la 2.0
  cambió: juego.cuerpo → juego.fisica.cuerpo («lince migrar» lo cambia solo)`. `val` es un error
  de sintaxis que dice lo mismo.
- **En `lince comprobar` y en el editor**, sin ejecutar, un aviso por cada cosa de la 1.x.
- Las **anotaciones de tipo** se comprueban también al darle a una variable otro valor, en los
  campos con tipo y en los tipos de clase (en la 1.x solo el valor inicial y los parámetros de
  tipos sencillos): `ErrorTipo`.

```bash
lince migrar --comprobar .        # qué cambiaría, archivo por archivo; sale con 1 si hay algo
lince migrar .                    # lo cambia (una carpeta y sus subcarpetas, o unos archivos)
lince migrar --mostrar juego.lince # el resultado, a la salida, sin tocar el archivo
```

`lince migrar` solo toca lo que cambia: los comentarios, los espacios y los saltos de línea se
quedan como estaban. Lo que no puede saber solo lo marca con ✋, por ejemplo
`juego.reproducir(s, vol)` (¿`vol` es el volumen o unas opciones?); si era el volumen, el
programa lo dice al ejecutarse, que sí lo sabe.

| Antes (1.x) | En la 2.0 |
|---|---|
| `juego.fisica(op)` · `juego.cuerpo` · `juego.avanzar_fisica` · `juego.quitar_cuerpo` · `juego.tocando` · `juego.empujar` · `juego.bisagra` · `juego.cuerda` · `juego.quitar_union` · `juego.puntos_union` · `juego.centro_cuerpo` · `juego.puntos_cuerpo` · `juego.dibujar_cuerpo` | `juego.fisica.mundo(op)` · `.cuerpo` · `.avanzar` · `.quitar` · `.tocando` · `.empujar` · `.bisagra` · `.cuerda` · `.quitar_union` · `.puntos_union` · `.centro` · `.puntos` · `.dibujar` |
| `juego.mapa(filas, t)` · `juego.mapa_tiled` · `juego.casilla` · `juego.poner_casilla` · `juego.solido` · `juego.casilla_en` · `juego.buscar_en_mapa` · `juego.mover_en_mapa` · `juego.dibujar_mapa` · `juego.dibujar_tiled` · `juego.camino` | `juego.mapa.crear(filas, t)` · `.tiled` · `.casilla` · `.poner` · `.solido` · `.casilla_en` · `.buscar` · `.mover` · `.dibujar` · `.dibujar_tiled` · `.camino` |
| `reproducir(s, 0.5, verdadero)` · `musica(ruta, 0.5)` | `reproducir(s, {"volumen": 0.5, "bucle": verdadero})` · `musica(ruta, {"volumen": 0.5})` |
| `texto(t, x, y, 2, color)` · `texto(t, x, y, FUENTE)` | `texto(t, x, y, {"escala": 2, "color": color})` · `texto(t, x, y, {"fuente": FUENTE})` |
| `colision(x1, y1, w1, h1, x2, y2, w2, h2)` · `colision_circulos(...)` · `colision_circulo_rect(...)` · `dentro(px, py, x, y, w, h)` | `colision(a, b)` con puntos, cajas y círculos `{"centro": [x, y], "radio": r}` |
| `posicion_camara()` · `camara(x, y, {"giro": g})` | `camara_actual()` · `camara(x, y, {"angulo": g})` |
| `guardar` · `cargar` · `olvidar` · `borrar_particulas` | `guardar_partida` · `cargar_partida` · `olvidar_partida` · `quitar_particulas` |
| `funcion f(val numero x)` | `funcion f(numero x)` |
| `texto.dividir(t, ",")` · `texto.posicion(t, x)` · `texto.extraer(t, a, b)` … | `t.dividir(",")` · `t.posicion(x)` · `t.extraer(a, b)` … |
| `texto.a_numero(t)` · `texto.de_numero(n)` · `texto.repetir(t, n)` · `texto.es_vacio(t)` | `a_numero(t)` · `a_texto(n)` · `t * n` · `t == ""` |

---

## Formatear (`lince formatear`)

```bash
lince formatear juego.lince libs/*.lince   # los deja con el estilo de Lince
lince formatear --comprobar *.lince        # no toca nada; sale con 1 si alguno no lo tiene
lince formatear --mostrar juego.lince      # escribe el resultado en la salida (para un editor)
```

El estilo de Lince es uno solo:

- 4 espacios de sangría por cada llave, corchete o paréntesis que sigue abierto. Una línea que
  sigue la anterior (porque esta acaba en un operador, o la siguiente empieza por `y`, `o`, `.`…)
  lleva uno más; los parámetros de `funcion f(a,` que siguen en otra línea, dos más, para que no
  se confundan con el cuerpo.
- Un espacio alrededor de los operadores (`a + b`, `x = 1`, `a ?? b`) y después de `,`, `;` y `:`;
  ninguno en `f(x)`, `l[0]`, `a.b`, `-x` ni `i++`.
- Los bloques llevan espacio dentro (`si x > 0 { escribir(x) }`) y los diccionarios no
  (`{"vida": 3}`).
- Sin espacios al final de las líneas, sin líneas en blanco al principio ni al final y como mucho
  dos seguidas.

No cambia nada más: ni dónde se parten las líneas, ni los textos, ni los comentarios (un
comentario al final de una línea conserva su hueco). Antes de escribir, vuelve a leer el resultado
y comprueba que es el mismo programa, token a token; si no, no toca el archivo. Con un error de
sintaxis, tampoco. El editor (`lince lsp`) formatea igual, y la extensión de VS Code lo hace al
guardar.

---

## La ayuda, en los comentarios (`lince documentar`)

Los comentarios que van justo encima de una función, clase, interfaz, método, enumeración, `fijo`
o `sea` (sin una línea en blanco entre medias) son su ayuda. El primer bloque de comentarios del
archivo, si va separado del código por una línea en blanco, es la ayuda del archivo entero.

```lince
# Lo que tarda en cruzar la pantalla a esa velocidad.
funcion cruzar(numero velocidad): numero {
    devolver 320 / velocidad
}
```

El editor la enseña al pasar el ratón por el nombre (también si viene de otro archivo importado).
`lince documentar libreria.lince` escribe una página en Markdown con la firma y la ayuda de cada
cosa (`-o AYUDA.md` la guarda en un archivo). Lo que empieza por `_` o es `privado` no sale, ni
las variables `sea` sin comentario; las rayas de adorno (`# ─────`) tampoco.

---

## Pruebas y cobertura (`lince probar`)

```bash
lince probar                      # las de la carpeta actual y sus subcarpetas
lince probar pruebas              # las de una carpeta
lince probar prueba_x.lince       # una sola
lince probar --sin-cobertura
lince probar --aceptar            # las capturas de ahora pasan a ser las buenas (ver abajo)
```

Una prueba es un archivo que se llama `prueba_algo.lince` o `algo_prueba.lince` (normalmente con
el módulo [`pruebas`](#pruebas)). Cada una se ejecuta aparte, como con `lince prueba_algo.lince`,
y pasa si termina bien; de las que fallan se enseña lo que escribieron. `lince probar` sale con 1
si alguna falla.

Luego viene la cobertura: para cada archivo que han usado las pruebas (sin contar las propias
pruebas ni las bibliotecas de Lince), qué parte de sus sentencias se ha ejecutado alguna vez, y las
líneas que no ha probado ninguna:

```
    70%  libs/cuentas.lince   sin probar: 10, 16-17
```

### Pruebas de juegos

Una prueba también puede **jugar el juego sola**: `juego.jugar` lo lanza en otro proceso, sin
ventana y siempre igual (fotogramas de 1/60 s, la misma semilla de números aleatorios y las
partidas guardadas vacías), con un **guion** de entradas, y guarda como PNG las **capturas** de los
fotogramas que se pidan. Luego se mira lo que escribió, un píxel o si una captura se ve **igual que
la vez anterior**:

```lince
# prueba_salto.lince
importar "juego"
importar "pruebas"

sea r = juego.jugar("mi_juego.lince", {
    "guion": ["30:derecha:20", "50:espacio", "80:mando1:a", "100:toque:240:135"],
    "capturas": [60, 120]
})
pruebas.afirmar("termina bien", r["ok"])
pruebas.afirmar("llega a la meta", r["salida"].contiene("¡Meta!"))
pruebas.igual("el jugador, amarillo", juego.pixel(r["capturas"][0], 100, 200), [250, 200, 60, 255])
pruebas.afirmar("el salto se ve igual", juego.igual_que_antes(r["capturas"][0], "salto"))
pruebas.resumen()
```

Las rutas (el juego, las capturas y las referencias) se buscan **junto a la prueba**, se lance
`lince probar` desde donde se lance, y el juego se juega desde su carpeta, como cuando se lanza a
mano. Cada `jugar` deja sus capturas en su propia carpeta (`capturas/prueba_salto_1`,
`capturas/prueba_salto_2`...), así que las de un `jugar` no pisan las de otro.

La primera vez, `igual_que_antes` guarda la captura como **referencia** (en `referencias/salto.png`,
para subirla con el juego) y `lince probar` lo dice con un 📸. Las siguientes, la compara: si algo
cambia, la prueba falla, dice qué parte de la imagen ha cambiado y deja junto a la captura una
imagen con lo que cambia en magenta. Si el cambio está bien (has cambiado el dibujo a propósito),
`lince probar --aceptar` guarda las capturas nuevas como referencias. La cobertura también cuenta
el código del juego que se ha ejecutado al jugarlo.

| Función | Qué hace |
|---|---|
| `juego.jugar(archivo[, opciones])` | juega ese juego en otro proceso y devuelve `{"ok", "codigo", "salida", "error", "capturas"}` (las rutas, en el orden pedido). Opciones: `guion` (lista de entradas: `"30:derecha:20"` mantiene derecha desde el fotograma 30 durante 20, `"50:espacio"` la pulsa en el 50, `"40:mando1:a"` es un botón o un eje del mando 1, `"70:toque:240:135"` toca la pantalla —o hace clic— ahí, `"30:deslizar:100:300:250:300:6"` apoya el dedo en el primer punto en el fotograma 30, lo lleva en línea recta durante 6 fotogramas —6 si no se dice— y lo levanta en el segundo; `"toque2"` y `"deslizar2"` son un segundo dedo, para probar gestos con dos), `capturas` (los fotogramas, contando desde 0), `fotogramas` (cuántos juega: por defecto, hasta la última captura, o 300), `carpeta` (dónde van las capturas; por defecto, una para cada `jugar`), `semilla` (1), `escena` (empezar en esa escena), `escribir` (lo que teclea cuando el juego pide texto), `conexion` (lo que da `sistema.conexion()`: `"con"`, `"sin"`, `"medida"` o `"desconocida"`), `anuncios` y `compras` (su simulación, como `LINCE_ANUNCIOS` y `LINCE_COMPRAS`) y `argumentos` |
| `juego.igual_que_antes(captura, nombre[, opciones])` | ¿se ve como la referencia? (la primera vez la guarda y dice que sí). Opciones: `carpeta` (`"referencias"`), `tolerancia` (cuánto puede cambiar cada color sin contar, de 0 a 255) y `margen` (qué parte de la imagen puede cambiar, de 0 a 1) |
| `juego.pixel(ruta, x, y)` | `[r, g, b, a]` de ese punto de una imagen guardada |
| `juego.comparar_imagenes(a, b[, opciones])` | `{"distintos", "total", "parte", "ancho", "alto", "mismo_tamaño"}`: cuántos píxeles cambian. Opciones: `tolerancia` y `diferencias` (la ruta de un PNG con lo que cambia en magenta) |

El guion es el mismo que el de `LINCE_JUEGO_GUION` y se puede grabar jugando con
`LINCE_JUEGO_GRABAR_GUION=guion.txt lince mi_juego.lince` (con las teclas, los toques y los deslizamientos), y ese texto vale tal
cual: `"guion": archivos.leer("guion.txt")`. `jugar` e `igual_que_antes` están escritos en Lince,
en `juego.lince`; `pixel` y `comparar_imagenes`, en C, por la velocidad.

---

## Perfil (`lince perfil`)

`lince perfil juego.lince [argumentos]` ejecuta el programa como siempre y, al terminar, escribe
en qué se ha ido el tiempo. En un juego, por fotograma (de un `juego.presentar()` al siguiente):

| Parte | Qué es |
|---|---|
| Tu código (Lince) | el código del juego y las bibliotecas escritas en Lince |
| Funciones de los módulos | las de C: `juego.dibujar`, `juego.texto`, `juego.sonar`… |
| Mostrar el fotograma y esperar al siguiente | lo que hace `juego.presentar()` al final: con 60 fotogramas por segundo, casi todo es esperar |

También el fotograma más lento y lo que tardó en arrancar (lo de antes del primer fotograma no
cuenta en lo demás). Después, las funciones que más tardan, cada una con su propio tiempo, sin el
de las funciones que llama, y cuántas veces se han llamado. Sin ventana, todo es el tiempo total.
Medir hace el programa algo más lento.

---

## Depurador

```bash
lince depurar programa.lince [argumentos]
```

Ejecuta el programa parándose en la primera línea. Comandos:

| Comando | Qué hace |
|---------|----------|
| `s` / `paso` | ejecuta la siguiente línea, entrando en las funciones |
| `n` / `siguiente` | ejecuta la siguiente línea sin entrar en las funciones |
| `o` / `salir` | sigue hasta salir de la función actual |
| `c` / `continuar` | sigue hasta el siguiente punto de parada (o el final) |
| `b 12`, `b lib.lince:5` | pone un punto de parada; `bs` los lista y `d n` borra el n-ésimo |
| `l`, `l 20` | muestra el código alrededor de la línea actual o de la indicada |
| `p expr` | evalúa una expresión en el ámbito actual (`p x * 2`, o `p x = 5` para cambiarla) |
| `v` / `g` | variables locales / globales |
| `bt` | pila de llamadas |
| `q` | termina el programa |

Si no hay más entrada (stdin cerrado), el programa sigue hasta el final.

`v n` enseña las variables del marco `n` de la pila (el 0 es donde está parado), y `bt` dice
de qué fichero es cada marco: el depurador sigue a las funciones de los ficheros importados.

### Para un IDE: `lince depurar --ide`

```bash
lince depurar --ide programa.lince [argumentos]
```

Los mismos comandos por stdin, con respuestas pensadas para un programa. Cada mensaje del
depurador es **una línea de stdout** que empieza por `@lince ` y sigue con un objeto JSON. Lo
que escribe el programa y los errores `❌` salen igual que siempre, en orden. No salen el
saludo, el `(lince-dbg)` ni las líneas con `→`.

Las rutas son relativas a la carpeta del programa principal, siempre con `./` y con `/`
(`./prog.lince`, `./libs/util.lince`), también la del principal. Se compara con la ruta
entera.

Eventos:

| Evento | Cuándo |
|--------|--------|
| `{"evento":"parado","motivo":"inicio","archivo":"./prog.lince","linea":1}` | al empezar: aquí el IDE manda sus `b` y luego `c` |
| `"motivo":"paso"` | tras `s`, `n` u `o` |
| `"motivo":"parada"` | en un punto de parada |
| `"motivo":"pausa"` | tras el comando `pausa` |
| `"motivo":"error"`, con `"mensaje"` | antes de acabar por un error que no captura ningún `intentar`; se pueden mirar las variables y la pila |
| `{"evento":"terminado","codigo":0}` | al acabar (1 si acabó por un error) |

Respuestas (una línea por comando que pide algo):

| Comando | Respuesta |
|---------|-----------|
| `v [n]` / `g` | `{"respuesta":"variables","variables":[{"nombre":"n","tipo":"numero","valor":"1"}]}` |
| `bt` | `{"respuesta":"pila","marcos":[{"funcion":"doble","archivo":"./libs/util.lince","linea":2},{"funcion":null,"archivo":"./prog.lince","linea":6}]}`, del más profundo al principal |
| `p expr` | `{"respuesta":"valor","tipo":"texto","valor":"\"hola\\nadios\""}` o `{"respuesta":"valor","error":"ErrorNulo: ..."}`; vale cualquier expresión (`p a + 1`, `p [a, b]`) |
| `b <ruta>:<línea>` | `{"respuesta":"parada","archivo":"./libs/util.lince","linea":2}` |
| `d <ruta>:<línea>` | `{"respuesta":"quitada","archivo":"./libs/util.lince","linea":2}` |
| un fallo | `{"respuesta":"error","mensaje":"..."}` |

El `valor` está escrito como en el código, en una línea; los textos llevan comillas, `\n` y
`\"`. Si es muy largo, se corta hacia los 200 caracteres y acaba en `…`.

**Pausa:** `pausa` llega aunque el programa esté corriendo (un hilo lee stdin; no usa
señales, que en Windows no sirven). El programa se para en la siguiente sentencia, con
`"motivo":"pausa"`. Mientras corre, solo se atienden `pausa`, `b`, `d` y `q`.

---

## REPL interactivo

```bash
lince          # abre el REPL
lince prog.lince               # ejecuta archivo
lince prog.lince arg1 arg2     # con argumentos
lince nuevo mi_juego           # carpeta con un juego pequeño listo para cambiar
lince compilar prog.lince      # crea un ejecutable autónomo
lince repartir juego.lince     # carpeta y .zip para compartir el juego
lince depurar prog.lince       # depurador paso a paso
```

### Comandos del REPL

| Comando | Descripción |
|---------|-------------|
| `:ayuda` | muestra la ayuda |
| `:salir` | cierra el REPL |
| `:limpiar` | limpia la pantalla |
| `:historial` | muestra el historial |
| `:modulos` | lista módulos disponibles |
| `:cargar arch.lince` | ejecuta un archivo |

Atajos: ↑/↓ historial, ←/→ cursor, Inicio/Fin, Supr.

---

## Tests

```bash
make test                              # tests del intérprete
./lince tests/runner_compilador.lince  # tests de los ejecutables empaquetados
```

**Tests del intérprete:** los programas de `tests/lince/`, cada uno con su salida esperada (`.esperado`).

**Tests de los ejecutables:** programas de `tests/compilador/` que se empaquetan, se ejecutan y se comparan con su salida esperada, más `probar_empaquetado.sh` (argumentos, código de salida, archivos importados).

---

## Compatibilidad

| Plataforma | Estado | Compilar con |
|------------|--------|--------------|
| Linux | ✅ Probado en la CI | `make` (para jugar: `libsdl2-2.0-0`) |
| Windows (MSYS2 UCRT64) | ✅ Probado en la CI | `make` (para jugar: `SDL2.dll` junto al ejecutable) |
| Windows desde Linux | ✅ | `make windows` (compilación cruzada con MinGW) |

---

## Cómo compilar

```bash
make              # compilar
make test         # tests del intérprete
make clean        # limpiar binarios
make install      # instalar en el sistema
```

---

## Estructura del proyecto

```
lince/
├── src/
│   ├── main.c          # punto de entrada y subcomandos CLI
│   ├── lexer.c/h       # análisis léxico
│   ├── parser.c/h      # análisis sintáctico (AST)
│   ├── interprete.c/h  # ejecución del AST
│   ├── corrutina.c/h   # una pila para cada tarea (ucontext / fibras de Windows)
│   ├── modulos.c/h     # módulos estándar
│   ├── empaquetado.c/h # lince compilar: ejecutables autónomos
│   ├── repartir.c/h    # lince repartir: carpeta y .zip con el juego y SDL2
│   ├── web.c/h         # el juego en el navegador (ver web/LEEME.md)
│   ├── steam.c/h       # la parte en C del módulo steam
│   ├── recarga.c/h     # recarga en caliente de los juegos
│   ├── imagen.c/h      # PNG, JPG... (stb_image)
│   ├── ogg.c/h         # Ogg Vorbis (stb_vorbis)
│   ├── letra.c/h       # fuentes .ttf y .otf (stb_truetype)
│   ├── juego.h         # módulo juego (SDL2 cargada al ejecutar)
│   ├── terceros/       # stb_image, stb_vorbis y stb_truetype, tal cual
│   ├── repl.c/h        # REPL interactivo con historial
│   ├── paquetes.c/h    # gestor de paquetes (y lince.paquetes)
│   ├── revisor.c/h     # avisos sin ejecutar (lince comprobar, el editor)
│   ├── formatear.c/h   # lince formatear
│   ├── migrar.c/h      # lince migrar (y los avisos de comprobar sobre el código de la 1.x)
│   ├── documentar.c/h  # la ayuda de los comentarios (lince documentar, el editor)
│   ├── probar.c/h      # lince probar: las pruebas y su cobertura
│   ├── zstd.c/h        # descomprimir zstd (capas de Tiled)
│   └── plataforma.h    # compatibilidad multiplataforma
├── tests/
│   ├── runner.lince           # runner de tests del intérprete
│   ├── runner_compilador.lince # runner de tests de los ejecutables
│   ├── lince/                 # tests del intérprete
│   └── compilador/            # tests de los ejecutables empaquetados
├── editores/           # soporte VSCode, Sublime, Notepad++
├── examples/           # minijuegos de ejemplo
├── ESPECIFICACION.md
├── README.md
├── LICENSE
└── Makefile
```

---

*🐆 Lince — ágil, preciso, para hacer juegos.*
