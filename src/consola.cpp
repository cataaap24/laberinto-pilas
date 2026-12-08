#include "consola.h"

#include <string>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#    define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#  endif
#else
#  include <chrono>
#  include <thread>
#  include <unistd.h>
#endif

namespace consola {

namespace {
const char* RESET = "\x1b[0m";
const char* PARED = "\x1b[90;100m";      // gris sobre gris
const char* CAMINO = "\x1b[1;33m";       // amarillo
const char* RETROCESO = "\x1b[31m";      // rojo
const char* SALIDA = "\x1b[30;42m";      // fondo verde
const char* RATON = "\x1b[1;97;45m";     // blanco sobre magenta
const char* REGLA = "\x1b[2m";           // atenuado

int digitos(int n) {
    int d = 1;
    while (n >= 10) {
        n /= 10;
        ++d;
    }
    return d;
}

// Muestra cuantas veces se paso por una celda (solo si fue mas de una vez,
// como en la version original del laboratorio).
char simboloConVisitas(char base, int visitas) {
    if (visitas <= 1) return base;
    if (visitas > 9) return '+';
    return static_cast<char>('0' + visitas);
}
}  // namespace

bool preparar() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE salida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (salida == INVALID_HANDLE_VALUE || !GetConsoleMode(salida, &modo)) {
        return false;
    }
    return SetConsoleMode(salida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    return isatty(STDOUT_FILENO) != 0;
#endif
}

void limpiarPantalla(std::ostream& os) {
    os << "\x1b[H\x1b[2J";
}

void esperar(int milisegundos) {
    if (milisegundos <= 0) return;
#ifdef _WIN32
    Sleep(static_cast<DWORD>(milisegundos));
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(milisegundos));
#endif
}

void dibujar(std::ostream& os, const Laberinto& lab,
             const Solucionador* solucionador, bool color) {
    const int anchoEtiqueta = digitos(lab.filas() - 1) + 1;
    const std::string margen(anchoEtiqueta, ' ');

    // Regla de columnas: decenas (si hacen falta) y unidades.
    if (color) os << REGLA;
    if (lab.columnas() > 10) {
        os << margen;
        for (int c = 0; c < lab.columnas(); ++c) {
            os << (c % 10 == 0 ? static_cast<char>('0' + (c / 10) % 10) : ' ');
        }
        os << '\n';
    }
    os << margen;
    for (int c = 0; c < lab.columnas(); ++c) {
        os << static_cast<char>('0' + c % 10);
    }
    if (color) os << RESET;
    os << '\n';

    const bool mostrarRaton = solucionador != nullptr &&
                              solucionador->estado() != Solucionador::Estado::Atrapado;

    for (int f = 0; f < lab.filas(); ++f) {
        std::string etiqueta = std::to_string(f);
        if (color) os << REGLA;
        os << std::string(anchoEtiqueta - 1 - etiqueta.size(), ' ') << etiqueta << ' ';
        if (color) os << RESET;

        for (int c = 0; c < lab.anchoFila(f); ++c) {
            Punto p{f, c};
            char marca = lab.celda(p);
            int visitas = lab.visitas(p);

            if (!color) {
                if (mostrarRaton && p == solucionador->posicion()) {
                    os << 'R';
                } else if (marca == Laberinto::CAMINO || marca == Laberinto::RETROCESO) {
                    os << simboloConVisitas(marca, visitas);
                } else {
                    os << marca;
                }
                continue;
            }

            if (mostrarRaton && p == solucionador->posicion()) {
                os << RATON << 'R' << RESET;
            } else if (lab.esPared(p)) {
                os << PARED << marca << RESET;
            } else if (marca == Laberinto::CAMINO) {
                os << CAMINO << simboloConVisitas('O', visitas) << RESET;
            } else if (marca == Laberinto::RETROCESO) {
                os << RETROCESO << simboloConVisitas('-', visitas) << RESET;
            } else if (lab.esSalida(p)) {
                os << SALIDA << ' ' << RESET;
            } else {
                os << ' ';
            }
        }
        os << '\n';
    }
}

void leyenda(std::ostream& os, bool color) {
    if (color) {
        os << RATON << 'R' << RESET << " ratón   "
           << CAMINO << 'O' << RESET << " camino actual   "
           << RETROCESO << '-' << RESET << " retroceso   "
           << SALIDA << ' ' << RESET << " salida   "
           << "2..9 veces que pasó por la celda\n";
    } else {
        os << "R ratón   O camino actual   - retroceso   "
              "2..9 veces que pasó por la celda\n";
    }
}

}  // namespace consola
