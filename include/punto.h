#ifndef PUNTO_H
#define PUNTO_H

#include <ostream>

// Representa una celda del laberinto (fila, columna).
struct Punto {
    int fila;
    int columna;

    bool operator==(const Punto& otro) const {
        return fila == otro.fila && columna == otro.columna;
    }
    bool operator!=(const Punto& otro) const {
        return !(*this == otro);
    }
    friend std::ostream& operator<<(std::ostream& os, const Punto& p) {
        return os << "(" << p.fila << ", " << p.columna << ")";
    }
};

// Marca que se apila encima de una celda cuando el raton llega a una
// interseccion (mas de un camino posible). Al retroceder, el raton desapila
// hasta encontrar esta marca y asi sabe a que interseccion debe volver.
// Usa coordenadas imposibles para no confundirse con una celda real.
constexpr Punto TOKEN_DECISION{-1, -1};

#endif // PUNTO_H
