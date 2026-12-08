#include "laberinto.h"

#include <algorithm>
#include <fstream>
#include <sstream>

bool Laberinto::cargarArchivo(const std::string& ruta, std::string& error) {
    // Modo binario: asi leemos los '\r' de archivos guardados en Windows y los
    // quitamos nosotros, en lugar de depender del sistema operativo.
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        error = "No se pudo abrir el archivo '" + ruta + "'.";
        return false;
    }
    std::stringstream contenido;
    contenido << archivo.rdbuf();
    if (!cargarTexto(contenido.str(), error)) {
        return false;
    }
    nombre_ = ruta;
    return true;
}

bool Laberinto::cargarTexto(const std::string& texto, std::string& error) {
    std::vector<std::string> lineas;
    std::istringstream entrada(texto);
    std::string linea;
    while (std::getline(entrada, linea)) {
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }
        // '.' se acepta como celda libre: algunos editores borran los
        // espacios al final de la linea y eso destruiria las salidas.
        std::replace(linea.begin(), linea.end(), '.', LIBRE);
        lineas.push_back(linea);
    }

    // Se ignoran las lineas vacias al principio y al final del archivo.
    while (!lineas.empty() && lineas.front().empty()) lineas.erase(lineas.begin());
    while (!lineas.empty() && lineas.back().empty()) lineas.pop_back();

    if (lineas.empty()) {
        error = "El laberinto esta vacio.";
        return false;
    }
    for (std::size_t i = 0; i < lineas.size(); ++i) {
        if (lineas[i].empty()) {
            error = "Hay una linea vacia en medio del laberinto (fila " +
                    std::to_string(i) + ").";
            return false;
        }
    }

    int ancho = 0;
    for (const auto& l : lineas) ancho = std::max(ancho, static_cast<int>(l.size()));
    if (lineas.size() < 3 || ancho < 3) {
        error = "El laberinto debe medir al menos 3x3.";
        return false;
    }

    original_ = lineas;
    columnas_ = ancho;
    nombre_ = "(texto)";
    reiniciar();
    detectarSalidas();
    return true;
}

void Laberinto::reiniciar() {
    celdas_ = original_;
    visitas_.assign(original_.size(), std::vector<int>(columnas_, 0));
}

int Laberinto::anchoFila(int fila) const {
    if (fila < 0 || fila >= filas()) return 0;
    return static_cast<int>(celdas_[fila].size());
}

bool Laberinto::dentro(Punto p) const {
    return p.fila >= 0 && p.fila < filas() &&
           p.columna >= 0 && p.columna < anchoFila(p.fila);
}

bool Laberinto::esLibre(Punto p) const {
    return dentro(p) && celdas_[p.fila][p.columna] == LIBRE;
}

bool Laberinto::esPared(Punto p) const {
    return dentro(p) && original_[p.fila][p.columna] != LIBRE;
}

bool Laberinto::esSalida(Punto p) const {
    return std::find(salidas_.begin(), salidas_.end(), p) != salidas_.end();
}

char Laberinto::celda(Punto p) const {
    return dentro(p) ? celdas_[p.fila][p.columna] : '\0';
}

int Laberinto::visitas(Punto p) const {
    return dentro(p) ? visitas_[p.fila][p.columna] : 0;
}

void Laberinto::marcar(Punto p, char marca) {
    if (dentro(p)) celdas_[p.fila][p.columna] = marca;
}

void Laberinto::contarVisita(Punto p) {
    if (dentro(p)) ++visitas_[p.fila][p.columna];
}

// Una salida es una celda transitable que toca el exterior: alguno de sus
// cuatro vecinos cae fuera de la cuadricula. Esto cubre los bordes normales y
// tambien los "huecos" de una matriz irregular (una fila mas corta que la de
// arriba o la de abajo deja expuestas celdas que no estan en la ultima
// columna).
void Laberinto::detectarSalidas() {
    salidas_.clear();
    const Punto direcciones[4] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int f = 0; f < filas(); ++f) {
        for (int c = 0; c < anchoFila(f); ++c) {
            Punto p{f, c};
            if (original_[f][c] != LIBRE) continue;
            for (const Punto& d : direcciones) {
                if (!dentro({f + d.fila, c + d.columna})) {
                    salidas_.push_back(p);
                    break;
                }
            }
        }
    }
}
