#ifndef SOLUCIONADOR_H
#define SOLUCIONADOR_H

#include <vector>
#include "laberinto.h"
#include "punto.h"
#include "stack.h"

// Resuelve el laberinto con backtracking usando una pila (busqueda en
// profundidad). Avanza de a un paso para poder animar el recorrido.
//
// Idea del algoritmo:
//  - La pila `visitados` guarda el camino desde la entrada hasta la posicion
//    actual del raton (el tope es donde esta parado).
//  - Si en una celda hay mas de un camino libre, se apila TOKEN_DECISION
//    encima de ella y luego el vecino elegido.
//  - En un callejon sin salida se desapila (marcando '-') hasta encontrar el
//    token. Se quita el token y la interseccion queda en el tope: en el
//    siguiente paso se vuelve a evaluar y, como lo ya explorado esta marcado,
//    elige otro camino.
class Solucionador {
public:
    enum class Estado { EnCurso, Encontrada, Atrapado };
    enum class Evento { Avanza, Interseccion, Callejon, Retrocede, Salida, Atrapado };

    struct Paso {
        Evento evento;
        Punto punto;
    };

    Solucionador(Laberinto& laberinto, Punto entrada);

    // Ejecuta un paso del algoritmo. Si ya termino, no hace nada.
    Paso paso();
    // Ejecuta pasos hasta terminar.
    void resolver();

    Estado estado() const { return estado_; }
    bool terminado() const { return estado_ != Estado::EnCurso; }
    Punto posicion() const { return posicion_; }
    Punto entrada() const { return entrada_; }

    // Camino actual desde la entrada hasta el raton (sin tokens).
    std::vector<Punto> camino() const;
    const Stack<Punto>& pila() const { return visitados_; }

    int pasos() const { return pasos_; }
    int retrocesos() const { return retrocesos_; }
    int intersecciones() const { return intersecciones_; }
    int pilaMaxima() const { return pilaMaxima_; }

private:
    Laberinto& lab_;
    Punto entrada_;
    Punto posicion_;
    Stack<Punto> visitados_;
    Estado estado_ = Estado::EnCurso;
    bool retrocediendo_ = false;

    int pasos_ = 0;
    int retrocesos_ = 0;
    int intersecciones_ = 0;
    int pilaMaxima_ = 0;

    // Quita el tope (una celda), la marca como retroceso y decide si hay que
    // seguir retrocediendo.
    void desapilarCelda();
    void actualizarMaximo();
};

#endif // SOLUCIONADOR_H
