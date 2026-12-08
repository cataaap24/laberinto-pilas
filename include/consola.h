#ifndef CONSOLA_H
#define CONSOLA_H

#include <ostream>
#include "laberinto.h"
#include "solucionador.h"

// Utilidades de presentacion en la terminal (colores ANSI, animacion).
namespace consola {

// Prepara la consola (UTF-8 y colores en Windows). Devuelve true si la
// terminal entiende secuencias ANSI.
bool preparar();

void limpiarPantalla(std::ostream& os);
void esperar(int milisegundos);

// Dibuja el laberinto con reglas de coordenadas. Si `solucionador` no es
// nulo, se resalta la posicion del raton.
void dibujar(std::ostream& os, const Laberinto& lab,
             const Solucionador* solucionador, bool color);

void leyenda(std::ostream& os, bool color);

}  // namespace consola

#endif // CONSOLA_H
