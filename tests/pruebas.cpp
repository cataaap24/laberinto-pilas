// Pruebas automaticas sin dependencias externas.
// Compilar y ejecutar:  ctest   o   ./pruebas

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "laberinto.h"
#include "list.h"
#include "punto.h"
#include "solucionador.h"
#include "stack.h"

namespace {

int fallos = 0;
int total = 0;

void comprobar(bool condicion, const std::string& descripcion) {
    ++total;
    if (!condicion) {
        ++fallos;
        std::cout << "  FALLA: " << descripcion << "\n";
    }
}

template<typename Excepcion, typename F>
bool lanza(F f) {
    try {
        f();
    } catch (const Excepcion&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

Laberinto desdeTexto(const std::string& texto) {
    Laberinto lab;
    std::string error;
    if (!lab.cargarTexto(texto, error)) {
        throw std::runtime_error("laberinto de prueba invalido: " + error);
    }
    return lab;
}

// Verifica que el camino sea continuo, empiece en la entrada, termine en
// una salida y solo pise celdas libres del laberinto original.
bool caminoValido(const Laberinto& lab, const std::vector<Punto>& camino, Punto entrada) {
    if (camino.empty() || camino.front() != entrada) return false;
    if (!lab.esSalida(camino.back())) return false;
    for (std::size_t i = 0; i < camino.size(); ++i) {
        if (lab.esPared(camino[i])) return false;
        if (i > 0) {
            int df = camino[i].fila - camino[i - 1].fila;
            int dc = camino[i].columna - camino[i - 1].columna;
            if (std::abs(df) + std::abs(dc) != 1) return false;
        }
    }
    return true;
}

// Busqueda en anchura con std::vector, independiente de List/Stack, para
// tener una referencia contra la cual comparar.
bool hayCaminoBFS(const Laberinto& lab, Punto inicio) {
    std::vector<std::vector<bool>> visto(lab.filas(), std::vector<bool>(lab.columnas(), false));
    std::vector<Punto> cola{inicio};
    visto[inicio.fila][inicio.columna] = true;
    for (std::size_t i = 0; i < cola.size(); ++i) {
        Punto p = cola[i];
        if (lab.esSalida(p)) return true;
        const Punto vecinos[4] = {{p.fila - 1, p.columna}, {p.fila + 1, p.columna},
                                  {p.fila, p.columna - 1}, {p.fila, p.columna + 1}};
        for (const Punto& v : vecinos) {
            if (lab.dentro(v) && !lab.esPared(v) && !visto[v.fila][v.columna]) {
                visto[v.fila][v.columna] = true;
                cola.push_back(v);
            }
        }
    }
    return false;
}

void pruebasLista() {
    std::cout << "List\n";
    List<int> l;
    comprobar(l.empty() && l.size() == 0, "lista nueva vacia");
    l.insert(0, 2);
    l.insert(0, 1);
    l.insert(2, 3);
    comprobar(l.size() == 3, "tres elementos");
    comprobar(l.get(0) == 1 && l.get(1) == 2 && l.get(2) == 3, "orden 1 2 3");
    l.erase(1);
    comprobar(l.size() == 2 && l.get(1) == 3, "erase del medio");
    comprobar(lanza<std::out_of_range>([&] { l.erase(2); }), "erase(size) lanza");
    comprobar(lanza<std::out_of_range>([&] { l.get(-1); }), "get(-1) lanza");
    comprobar(lanza<std::out_of_range>([&] { l.insert(5, 0); }), "insert fuera de rango lanza");

    List<int> copia = l;  // constructor de copia
    copia.insert(0, 99);
    comprobar(l.size() == 2 && copia.size() == 3, "la copia es independiente");
    List<int> asignada;
    asignada.insert(0, 7);
    asignada = copia;  // asignacion
    comprobar(asignada.size() == 3 && asignada.get(0) == 99 && asignada.get(2) == 3,
              "asignacion copia en orden");
    asignada.clear();
    comprobar(asignada.empty() && copia.size() == 3, "clear no afecta a la otra lista");
}

void pruebasPila() {
    std::cout << "Stack\n";
    Stack<Punto> p;
    comprobar(p.empty(), "pila nueva vacia");
    comprobar(lanza<std::underflow_error>([&] { p.pop(); }), "pop en vacia lanza");
    comprobar(lanza<std::underflow_error>([&] { p.top(); }), "top en vacia lanza");
    p.push({1, 1});
    p.push(TOKEN_DECISION);
    p.push({2, 3});
    comprobar(p.size() == 3 && p.top() == Punto{2, 3}, "LIFO: tope es el ultimo");
    p.pop();
    comprobar(p.top() == TOKEN_DECISION, "token debajo del tope");
    Stack<Punto> otra = p;
    otra.pop();
    comprobar(p.size() == 2 && otra.size() == 1, "copiar una pila no comparte nodos");
}

void pruebasLectura() {
    std::cout << "Lectura y salidas\n";
    Laberinto lab = desdeTexto("\r\n#####\r\n#    \r\n#####\r\n\r\n");
    comprobar(lab.filas() == 3 && lab.columnas() == 5, "CRLF y lineas vacias ignoradas");
    comprobar(lab.salidas().size() == 1 && lab.esSalida({1, 4}), "salida en el borde derecho");

    // La fila 1 es mas corta: (2,3) queda expuesta hacia arriba.
    Laberinto irregular = desdeTexto("#####\n###\n#   #\n#####\n");
    comprobar(irregular.esSalida({2, 3}), "salida por hueco de matriz irregular");
    comprobar(irregular.salidas().size() == 1, "solo una salida en el irregular");

    Laberinto puntos = desdeTexto("#.###\n#...#\n#####\n");
    comprobar(puntos.esSalida({0, 1}) && !puntos.esPared({1, 2}), "'.' cuenta como libre");

    Laberinto vacio;
    std::string error;
    comprobar(!vacio.cargarTexto("\n\n", error), "archivo vacio rechazado");
    comprobar(!vacio.cargarTexto("##\n##\n", error), "menor que 3x3 rechazado");
    comprobar(!vacio.cargarTexto("###\n\n###\n#  \n", error), "linea vacia interna rechazada");
}

void pruebasSolucion() {
    std::cout << "Solucionador\n";
    const std::string original =
        "###### ###############\n"
        "#   #   ## ##        #\n"
        "#  #   #    ##########\n"
        "# #    ##  #### ### ##\n"
        "# #   # # ##         \n"
        "#          ##  ##  # #\n"
        "##### # #      ##  # #\n"
        "##### ###  # #  ##   #\n"
        "#          # #  # #  #\n"
        "##### #  # # #     # #\n"
        "####### ##############\n";

    Laberinto lab = desdeTexto(original);
    comprobar(lab.salidas().size() == 3, "laberinto original: 3 salidas");

    // Desde cada celda libre, el solucionador debe coincidir con un BFS
    // independiente: encuentra salida si y solo si alguna es alcanzable.
    // (El laberinto original tiene una camara cerrada en la fila 1.)
    int probadas = 0;
    int atrapadas = 0;
    bool todasBien = true;
    for (int f = 0; f < lab.filas(); ++f) {
        for (int c = 0; c < lab.anchoFila(f); ++c) {
            Punto entrada{f, c};
            if (lab.esPared(entrada)) continue;
            lab.reiniciar();
            bool esperado = hayCaminoBFS(lab, entrada);
            Solucionador s(lab, entrada);
            s.resolver();
            ++probadas;
            bool encontro = s.estado() == Solucionador::Estado::Encontrada;
            if (!esperado) ++atrapadas;
            if (encontro != esperado || (encontro && !caminoValido(lab, s.camino(), entrada))) {
                todasBien = false;
                std::cout << "    fallo desde " << entrada << "\n";
            }
        }
    }
    comprobar(probadas > 50 && todasBien, "coincide con BFS desde todas las celdas libres");
    comprobar(atrapadas == 8, "la camara cerrada del original tiene 8 celdas");

    // Sin salida alcanzable: la pila debe vaciarse y reportar atrapado.
    Laberinto cerrado = desdeTexto(
        "##########\n"
        "#   #    \n"
        "# # # ## \n"
        "#   #    \n"
        "##########\n");
    Solucionador s(cerrado, {1, 1});
    s.resolver();
    comprobar(s.estado() == Solucionador::Estado::Atrapado, "region cerrada: atrapado");
    comprobar(s.pila().empty(), "al quedar atrapado la pila termina vacia");

    // Nunca debe quedar un token sin su celda debajo ni en el fondo.
    lab.reiniciar();
    Solucionador paso(lab, {8, 1});
    bool pilaCoherente = true;
    while (!paso.terminado()) {
        paso.paso();
        std::vector<Punto> elementos;
        paso.pila().forEach([&](const Punto& p) { elementos.push_back(p); });
        if (!elementos.empty() && elementos.back() == TOKEN_DECISION) pilaCoherente = false;
        for (std::size_t i = 0; i + 1 < elementos.size(); ++i) {
            if (elementos[i] == TOKEN_DECISION && elementos[i + 1] == TOKEN_DECISION) {
                pilaCoherente = false;
            }
        }
    }
    comprobar(pilaCoherente, "tokens siempre sobre una celda y sin duplicarse");

    Solucionador pared(lab, {0, 0});
    comprobar(pared.terminado(), "entrada en una pared no arranca");
}

}  // namespace

int main() {
    pruebasLista();
    pruebasPila();
    pruebasLectura();
    pruebasSolucion();
    std::cout << "\n" << (total - fallos) << "/" << total << " comprobaciones correctas\n";
    return fallos == 0 ? 0 : 1;
}
