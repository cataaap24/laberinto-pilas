#ifndef LIST_H
#define LIST_H

#include <iostream>
#include <stdexcept>
#include <vector>

// Lista simplemente enlazada generica.
//
// Esta implementada completa en el header porque es una plantilla: el
// compilador necesita ver el cuerpo de cada metodo en el sitio donde se usa
// List<T>. Asi no hace falta instanciar a mano List<int>, List<Punto>, etc.

template<typename T>
struct Node {
    T data;
    Node<T>* next;
};

template<typename T>
class List {
public:
    List() : begin_(nullptr), count_(0) {}

    // Regla de tres: la lista es duena de sus nodos, asi que copiarla debe
    // copiar los nodos (no solo el puntero), si no dos listas compartirian
    // memoria y se liberaria dos veces.
    List(const List& otra) : List() { copiarDe(otra); }

    List& operator=(const List& otra) {
        if (this != &otra) {
            clear();
            copiarDe(otra);
        }
        return *this;
    }

    ~List() { clear(); }

    // Inserta value para que quede en la posicion pos (0 = inicio).
    void insert(int pos, const T& value) {
        if (pos < 0 || pos > count_) {
            throw std::out_of_range("List::insert: posicion fuera de rango");
        }
        Node<T>* nuevo = makeNode(value);
        if (pos == 0) {
            nuevo->next = begin_;
            begin_ = nuevo;
        } else {
            Node<T>* anterior = nodoEn(pos - 1);
            nuevo->next = anterior->next;
            anterior->next = nuevo;
        }
        ++count_;
    }

    // Elimina el elemento en la posicion pos.
    void erase(int pos) {
        if (pos < 0 || pos >= count_) {
            throw std::out_of_range("List::erase: posicion fuera de rango");
        }
        Node<T>* borrar;
        if (pos == 0) {
            borrar = begin_;
            begin_ = begin_->next;
        } else {
            Node<T>* anterior = nodoEn(pos - 1);
            borrar = anterior->next;
            anterior->next = borrar->next;
        }
        delete borrar;
        --count_;
    }

    T& get(int pos) {
        validarAcceso(pos);
        return nodoEn(pos)->data;
    }

    const T& get(int pos) const {
        validarAcceso(pos);
        return nodoEn(pos)->data;
    }

    int size() const { return count_; }
    bool empty() const { return count_ == 0; }

    void clear() {
        while (begin_) {
            Node<T>* siguiente = begin_->next;
            delete begin_;
            begin_ = siguiente;
        }
        count_ = 0;
    }

    // Recorre la lista del inicio al final aplicando f a cada elemento.
    template<typename F>
    void forEach(F f) const {
        for (Node<T>* cur = begin_; cur; cur = cur->next) {
            f(cur->data);
        }
    }

    void print(std::ostream& os = std::cout) const {
        if (empty()) {
            os << "No hay elementos en la lista." << std::endl;
            return;
        }
        forEach([&os](const T& x) { os << x << " "; });
        os << std::endl;
    }

    void printReverse(std::ostream& os = std::cout) const {
        if (empty()) {
            os << "No hay elementos en la lista." << std::endl;
            return;
        }
        std::vector<T> elementos;
        elementos.reserve(count_);
        forEach([&elementos](const T& x) { elementos.push_back(x); });
        for (int i = static_cast<int>(elementos.size()) - 1; i >= 0; --i) {
            os << elementos[i] << " ";
        }
        os << std::endl;
    }

private:
    Node<T>* begin_;
    int count_;

    static Node<T>* makeNode(const T& value) {
        return new Node<T>{value, nullptr};
    }

    Node<T>* nodoEn(int pos) const {
        Node<T>* cur = begin_;
        for (int i = 0; i < pos; ++i) {
            cur = cur->next;
        }
        return cur;
    }

    void validarAcceso(int pos) const {
        if (pos < 0 || pos >= count_) {
            throw std::out_of_range("List::get: posicion fuera de rango");
        }
    }

    // Copia los elementos en el mismo orden, enlazando siempre al final.
    void copiarDe(const List& otra) {
        Node<T>* ultimo = nullptr;
        for (Node<T>* cur = otra.begin_; cur; cur = cur->next) {
            Node<T>* nuevo = makeNode(cur->data);
            if (ultimo) {
                ultimo->next = nuevo;
            } else {
                begin_ = nuevo;
            }
            ultimo = nuevo;
        }
        count_ = otra.count_;
    }
};

#endif // LIST_H
