#ifndef LABERINTO_H
#define LABERINTO_H

#include <string>
#include <vector>
#include "punto.h"

// Guarda la cuadricula del laberinto, sus marcas y sus salidas.
//
// La matriz puede ser irregular: cada fila tiene su propio ancho. Una celda
// que queda "fuera" de una fila corta se trata como exterior del laberinto.
class Laberinto {
public:
    static constexpr char LIBRE = ' ';
    static constexpr char CAMINO = 'O';     // celda en el camino actual
    static constexpr char RETROCESO = '-';  // celda abandonada al retroceder

    // Carga desde archivo o texto. Devuelve false y llena `error` si falla.
    bool cargarArchivo(const std::string& ruta, std::string& error);
    bool cargarTexto(const std::string& texto, std::string& error);

    // Borra las marcas de una ejecucion anterior (vuelve al laberinto leido).
    void reiniciar();

    int filas() const { return static_cast<int>(celdas_.size()); }
    int columnas() const { return columnas_; }  // ancho de la fila mas larga
    int anchoFila(int fila) const;

    bool dentro(Punto p) const;
    bool esLibre(Punto p) const;   // dentro y sin marca ni pared
    bool esPared(Punto p) const;   // dentro y no transitable en el original
    bool esSalida(Punto p) const;

    char celda(Punto p) const;
    int visitas(Punto p) const;
    const std::vector<Punto>& salidas() const { return salidas_; }
    const std::string& nombre() const { return nombre_; }

    void marcar(Punto p, char marca);
    void contarVisita(Punto p);

private:
    std::vector<std::string> original_;
    std::vector<std::string> celdas_;
    std::vector<std::vector<int>> visitas_;
    std::vector<Punto> salidas_;
    int columnas_ = 0;
    std::string nombre_;

    void detectarSalidas();
};

#endif // LABERINTO_H
