#ifndef STACK_H
#define STACK_H

#include <stdexcept>
#include "list.h"

// Pila (LIFO) construida sobre la lista enlazada.
// El tope de la pila es la posicion 0 de la lista: push y pop son O(1)
// porque insertar y borrar al inicio de una lista enlazada no recorre nada.
template<typename T>
class Stack {
public:
    void push(const T& value) { list_.insert(0, value); }

    void pop() {
        if (empty()) {
            throw std::underflow_error("Stack::pop sobre una pila vacia");
        }
        list_.erase(0);
    }

    T& top() {
        if (empty()) {
            throw std::underflow_error("Stack::top sobre una pila vacia");
        }
        return list_.get(0);
    }

    const T& top() const {
        if (empty()) {
            throw std::underflow_error("Stack::top sobre una pila vacia");
        }
        return list_.get(0);
    }

    int size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }
    void clear() { list_.clear(); }

    // Recorre la pila desde el tope hasta el fondo.
    template<typename F>
    void forEach(F f) const { list_.forEach(f); }

private:
    List<T> list_;
};

#endif // STACK_H
