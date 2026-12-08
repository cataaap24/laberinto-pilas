# Laberinto con pilas

Laboratorio 4 de **Estructuras de Datos**: un ratón busca la salida de un laberinto usando **backtracking** con una **pila** implementada sobre una **lista enlazada** propia (sin `std::stack`). El laberinto puede tener **varias salidas** y filas de distinto largo (**matriz irregular**).

El proyecto incluye:

- Un programa de consola en C++17 con menú, colores, animación paso a paso y estadísticas.
- Un visualizador web (`docs/index.html`) con el mismo algoritmo, listo para publicarse con GitHub Pages, que muestra la pila en tiempo real.
- Pruebas automáticas y compilación continua en Linux y Windows con GitHub Actions.

![Visualizador web](docs/captura.png)

## Cómo funciona

El ratón guarda en la pila `visitados` el camino desde la entrada hasta donde está parado (el tope es su posición actual).

1. Toma la celda del tope, la marca con `O` y cuenta la visita.
2. Si esa celda es una salida, termina.
3. Busca vecinos libres (arriba, abajo, izquierda, derecha) y los apila en una pila auxiliar `alternativas`.
4. Si hay **más de un** vecino libre, es una intersección: apila un **token de decisión** `(-1, -1)` y luego el vecino elegido.
5. Si no hay vecinos libres es un **callejón sin salida**: desapila celdas (marcándolas con `-`) hasta encontrar el token, lo quita y vuelve a evaluar la intersección que quedó en el tope. Como lo ya explorado está marcado, elige otro camino.
6. Si la pila se vacía, no existe camino a ninguna salida: el ratón está atrapado.

Al terminar, la pila contiene exactamente el camino de la entrada a la salida.

```
Pila (tope arriba)          Laberinto
  (4, 20)  <- ratón          ...###O##
  T        <- token          ...OOOOOOR
  (4, 19)                    ...
  T
  (4, 18)
  ...
```

Una **salida** es cualquier celda libre que toca el exterior: el borde del laberinto o el hueco que deja una fila más corta que la de arriba o la de abajo. Así funcionan igual las matrices regulares y las irregulares.

En el dibujo, un número del 2 al 9 en una celda indica cuántas veces pasó el ratón por ella (ocurre en las intersecciones, que se reevalúan al volver).

## Compilar y ejecutar

Requiere un compilador con C++17 (g++ 7+, MinGW, Clang o Visual Studio 2019+).

**Con g++ (Windows con MinGW, Linux o macOS):**

```bash
g++ -std=c++17 -Wall -Iinclude src/main.cpp src/consola.cpp src/laberinto.cpp src/solucionador.cpp -o laberinto
./laberinto
```

En Windows (cmd o PowerShell) el ejecutable queda como `laberinto.exe` y se corre con `laberinto` o `.\laberinto`.

**Con CMake (también sirve para abrirlo directo en CLion o VS Code):**

```bash
cmake -S . -B build
cmake --build build
./build/laberinto
ctest --test-dir build      # pruebas
```

## Uso

Sin argumentos se abre un menú interactivo con el laberinto `mazes/maze.txt`:

```
1) Resolver desde una entrada
2) Ver salidas detectadas
3) Cargar otro laberinto
4) Velocidad de animación
0) Salir
```

La entrada se escribe como `fila columna` (también acepta `4,19` o `(4, 19)`). El dibujo trae reglas con los números de fila y columna para ubicarla fácil.

Opciones de línea de comandos:

| Opción | Efecto |
| --- | --- |
| `archivo` | Laberinto a cargar (por defecto `mazes/maze.txt`) |
| `--entrada F C` | Resuelve directamente desde la celda `(F, C)` y termina |
| `--velocidad MS` | Milisegundos entre pasos de la animación (60 por defecto, 0 sin animación) |
| `--sin-animacion` | Muestra solo el resultado final |
| `--sin-color` | Dibuja solo con caracteres, como la versión original |
| `--ayuda` | Muestra la ayuda |

Ejemplos:

```bash
./laberinto mazes/irregular.txt
./laberinto mazes/varias_salidas.txt --entrada 5 7 --velocidad 30
./laberinto --entrada 1 1 --sin-animacion --sin-color
```

Con `--entrada` el programa devuelve código 0 si encontró salida, 2 si el ratón quedó atrapado y 1 si hubo un error.

## Formato del laberinto

- Espacio o `.` es una celda libre. Cualquier otro carácter es pared (se suele usar `#`).
- Las filas pueden tener distinto largo.
- Se ignoran las líneas vacías al principio y al final, y los saltos de línea de Windows (`\r\n`).
- Mínimo 3x3.

Ojo: si una salida queda al final de una línea, ese espacio final es importante. Algunos editores lo borran al guardar; en ese caso usa `.` en su lugar. El repositorio ya trae `.editorconfig` y `.gitattributes` para que no se pierdan.

Laberintos incluidos en `mazes/`:

| Archivo | Qué muestra |
| --- | --- |
| `maze.txt` | El laberinto original del laboratorio (3 salidas y una cámara cerrada en la fila 1) |
| `irregular.txt` | Matriz irregular: sus dos salidas aparecen por filas más cortas, no por los bordes |
| `varias_salidas.txt` | Salidas en los cuatro lados |
| `atrapado.txt` | La zona de la izquierda no conecta con ninguna salida |

## Visualizador web

`docs/index.html` es una sola página sin dependencias. Se abre con doble clic o se publica en GitHub Pages:

1. En el repositorio: **Settings > Pages**.
2. En *Build and deployment* elige **Deploy from a branch**, rama `main` y carpeta `/docs`.
3. Queda disponible en `https://TU_USUARIO.github.io/NOMBRE_DEL_REPO/`.

Permite elegir los laberintos de ejemplo, pegar uno propio, hacer clic en una celda para poner al ratón, avanzar paso a paso o en automático y ver el contenido de la pila con sus tokens. Atajos: `Espacio` resolver o pausar, `→` un paso, `R` reiniciar.

## Estructura

```
include/
  punto.h          Punto (fila, columna) y TOKEN_DECISION
  list.h           Lista enlazada genérica (plantilla, regla de tres)
  stack.h          Pila sobre la lista (tope = inicio de la lista)
  laberinto.h      Lectura, marcas, contador de visitas y detección de salidas
  solucionador.h   Algoritmo de backtracking paso a paso
  consola.h        Dibujo con colores y animación
src/               Implementaciones y main.cpp (menú y argumentos)
tests/pruebas.cpp  Pruebas de List, Stack, lectura y solucionador
mazes/             Laberintos de ejemplo
docs/              Visualizador web (GitHub Pages)
```

## Pruebas

`tests/pruebas.cpp` comprueba la lista y la pila (incluidas copias y errores), la lectura de archivos con `\r\n`, la detección de salidas en matrices irregulares y que el solucionador coincida con una búsqueda en anchura independiente **desde cada celda libre** del laberinto original, además de que la pila nunca quede con tokens sueltos.

```bash
ctest --test-dir build --output-on-failure
```

## Cambios respecto a la versión original

- **Lectura en Linux/macOS:** el `maze.txt` tenía saltos de línea de Windows. Fuera de Windows el `\r` quedaba como un carácter más: la primera línea vacía se volvía una fila y la salida del borde derecho no se detectaba (el ratón pasaba por encima sin verla). Ahora se quitan los `\r` siempre.
- **Salidas en matriz irregular:** antes solo se buscaban en la primera y última fila y columna. Ahora una salida es cualquier celda libre con un vecino fuera de la cuadrícula, lo que incluye los huecos de filas más cortas.
- **Fuga de memoria:** `alternativas = Stack<Punto>()` copiaba la lista sin regla de tres, perdiendo los nodos anteriores en cada paso (y cualquier copia real de una pila habría liberado memoria dos veces). La lista ahora tiene constructor de copia, asignación y `clear()`, y `alternativas` es local a cada paso.
- **`List::erase`** aceptaba `pos == count` (acceso a un nodo inexistente) y borrar en una lista vacía rompía el programa. Ahora lanza `std::out_of_range`; `Stack::pop/top` en una pila vacía lanzan `std::underflow_error`.
- **Tokens duplicados:** si el ratón empezaba en una intersección se apilaban dos tokens. Se simplificó: siempre se apila uno por intersección.
- **Organización:** `punto.cpp` se incluía con `#include` desde tres archivos y no tenía guardas; ahora es `punto.h`. Las plantillas quedaron en sus headers, así que ya no hace falta instanciarlas a mano para cada tipo.
- **Uso:** coordenadas visibles en el dibujo, validación de la entrada con mensajes claros (pared, fuera de rango), elegir archivo, camino final y estadísticas, colores en Windows y Linux.

## Autores

<!-- Completa con los nombres y códigos de quienes hicieron el laboratorio. -->
- 
- 

Universidad de los Llanos, Ingeniería de Sistemas.
