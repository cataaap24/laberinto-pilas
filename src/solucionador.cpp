#include "solucionador.h"

#include <algorithm>

Solucionador::Solucionador(Laberinto& laberinto, Punto entrada)
    : lab_(laberinto), entrada_(entrada), posicion_(entrada) {
    if (!lab_.esLibre(entrada)) {
        estado_ = Estado::Atrapado;
        return;
    }
    visitados_.push(entrada);
    actualizarMaximo();
}

Solucionador::Paso Solucionador::paso() {
    if (estado_ == Estado::Encontrada) return {Evento::Salida, posicion_};
    if (estado_ == Estado::Atrapado) return {Evento::Atrapado, posicion_};

    // Fase de retroceso: se deshace el camino celda por celda.
    if (retrocediendo_) {
        Punto celda = visitados_.top();
        desapilarCelda();
        ++retrocesos_;
        if (estado_ == Estado::Atrapado) return {Evento::Atrapado, celda};
        return {Evento::Retrocede, celda};
    }

    // Fase de avance: el raton procesa la celda del tope.
    Punto actual = visitados_.top();
    posicion_ = actual;
    ++pasos_;
    lab_.contarVisita(actual);
    lab_.marcar(actual, Laberinto::CAMINO);

    if (lab_.esSalida(actual)) {
        estado_ = Estado::Encontrada;
        return {Evento::Salida, actual};
    }

    // Vecinos libres. Se apilan en una pila auxiliar de alternativas; el
    // raton toma la del tope (derecha, izquierda, abajo, arriba).
    const Punto vecinos[4] = {
        {actual.fila - 1, actual.columna},  // arriba
        {actual.fila + 1, actual.columna},  // abajo
        {actual.fila, actual.columna - 1},  // izquierda
        {actual.fila, actual.columna + 1},  // derecha
    };
    Stack<Punto> alternativas;
    for (const Punto& v : vecinos) {
        if (lab_.esLibre(v)) alternativas.push(v);
    }

    if (alternativas.empty()) {
        desapilarCelda();
        ++retrocesos_;
        if (estado_ == Estado::Atrapado) return {Evento::Atrapado, actual};
        return {Evento::Callejon, actual};
    }

    Evento evento = Evento::Avanza;
    if (alternativas.size() > 1) {
        visitados_.push(TOKEN_DECISION);
        ++intersecciones_;
        evento = Evento::Interseccion;
    }
    visitados_.push(alternativas.top());
    actualizarMaximo();
    return {evento, actual};
}

void Solucionador::resolver() {
    while (!terminado()) paso();
}

void Solucionador::desapilarCelda() {
    Punto celda = visitados_.top();
    visitados_.pop();
    lab_.marcar(celda, Laberinto::RETROCESO);

    if (visitados_.empty()) {
        estado_ = Estado::Atrapado;
        retrocediendo_ = false;
        return;
    }
    if (visitados_.top() == TOKEN_DECISION) {
        // Llegamos a la ultima interseccion: se quita el token y en el
        // siguiente paso el raton reevalua esa interseccion.
        visitados_.pop();
        retrocediendo_ = false;
    } else {
        retrocediendo_ = true;
    }
    // El raton queda parado en la celda que ahora esta en el tope.
    posicion_ = visitados_.top();
}

std::vector<Punto> Solucionador::camino() const {
    std::vector<Punto> resultado;
    visitados_.forEach([&resultado](const Punto& p) {
        if (p != TOKEN_DECISION) resultado.push_back(p);
    });
    // La pila se recorre del tope al fondo; el camino va de la entrada al raton.
    std::reverse(resultado.begin(), resultado.end());
    // Si el raton esta parado en el tope pero aun no lo proceso, el tope es
    // la proxima celda: solo cuenta si ya fue marcada como camino.
    if (!resultado.empty() && lab_.celda(resultado.back()) != Laberinto::CAMINO) {
        resultado.pop_back();
    }
    return resultado;
}

void Solucionador::actualizarMaximo() {
    pilaMaxima_ = std::max(pilaMaxima_, visitados_.size());
}
