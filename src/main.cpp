// Laberinto con pilas: un raton busca la salida usando backtracking.
//
// Uso:
//   laberinto [archivo] [--entrada FILA COLUMNA] [--velocidad MS]
//             [--sin-animacion] [--sin-color] [--ayuda]
//
// Sin --entrada se abre un menu interactivo.

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "consola.h"
#include "laberinto.h"
#include "solucionador.h"

namespace {

struct Configuracion {
    std::string archivo;
    bool color = false;
    bool animar = true;
    int milisegundos = 60;
    bool entradaFija = false;
    Punto entrada{0, 0};
};

void mostrarAyuda() {
    std::cout <<
        "Uso: laberinto [archivo] [opciones]\n\n"
        "  archivo                  laberinto a cargar (por defecto mazes/maze.txt)\n"
        "  --entrada FILA COLUMNA   resuelve directamente desde esa celda y termina\n"
        "  --velocidad MS           milisegundos entre pasos de la animación (60)\n"
        "  --sin-animacion          muestra solo el resultado final\n"
        "  --sin-color              dibuja con caracteres simples\n"
        "  --ayuda                  muestra este mensaje\n\n"
        "Formato del archivo: '#' (u otro caracter) es pared, espacio o '.' es libre.\n"
        "Las filas pueden tener distinto largo (matriz irregular).\n"
        "Código de salida con --entrada: 0 encontró salida, 2 atrapado, 1 error.\n";
}

bool aEntero(const std::string& texto, int& valor) {
    try {
        std::size_t usados = 0;
        valor = std::stoi(texto, &usados);
        return usados == texto.size();
    } catch (...) {
        return false;
    }
}

bool existe(const std::string& ruta) {
    std::ifstream f(ruta);
    return static_cast<bool>(f);
}

// Busca el laberinto por defecto tanto si se ejecuta desde la raiz del
// proyecto como desde una carpeta de compilacion (build/, cmake-build-*/).
std::string archivoPorDefecto() {
    const char* candidatos[] = {"mazes/maze.txt", "maze.txt",
                                "../mazes/maze.txt", "../../mazes/maze.txt"};
    for (const char* ruta : candidatos) {
        if (existe(ruta)) return ruta;
    }
    return "mazes/maze.txt";
}

// Lee una linea de la entrada estandar. Devuelve false si se cerro (EOF).
bool leerLinea(const std::string& mensaje, std::string& linea) {
    std::cout << mensaje << std::flush;
    if (!std::getline(std::cin, linea)) {
        std::cout << '\n';
        return false;
    }
    return true;
}

// Acepta "4 19", "4,19" o "(4, 19)".
bool interpretarCoordenada(std::string texto, Punto& p) {
    for (char& ch : texto) {
        if (ch == ',' || ch == '(' || ch == ')' || ch == ';') ch = ' ';
    }
    std::istringstream in(texto);
    std::string resto;
    if (!(in >> p.fila >> p.columna)) return false;
    return !(in >> resto);
}

void mostrarSalidas(const Laberinto& lab) {
    if (lab.salidas().empty()) {
        std::cout << "Este laberinto no tiene salidas.\n";
        return;
    }
    std::cout << "Salidas detectadas (" << lab.salidas().size() << "):";
    int n = 0;
    for (const Punto& s : lab.salidas()) {
        std::cout << (n++ % 6 == 0 ? "\n  " : "  ") << s;
    }
    std::cout << '\n';
}

void mostrarResumen(const Laberinto& lab, const Configuracion& cfg) {
    std::cout << "Laberinto: " << lab.nombre() << "  (" << lab.filas() << " filas, "
              << lab.columnas() << " columnas máx., " << lab.salidas().size()
              << " salidas)\n\n";
    consola::dibujar(std::cout, lab, nullptr, cfg.color);
    std::cout << '\n';
}

std::string describir(const Solucionador::Paso& paso) {
    std::ostringstream os;
    switch (paso.evento) {
        case Solucionador::Evento::Avanza:
            os << "Avanza por " << paso.punto;
            break;
        case Solucionador::Evento::Interseccion:
            os << "Intersección en " << paso.punto << ": se apila un token de decisión";
            break;
        case Solucionador::Evento::Callejon:
            os << "Callejón sin salida en " << paso.punto << ". Retrocediendo...";
            break;
        case Solucionador::Evento::Retrocede:
            os << "Retrocede, desapila " << paso.punto;
            break;
        case Solucionador::Evento::Salida:
            os << "¡Salida encontrada en " << paso.punto << "!";
            break;
        case Solucionador::Evento::Atrapado:
            os << "La pila quedó vacía: no hay más caminos";
            break;
    }
    return os.str();
}

void mostrarPila(const Solucionador& s) {
    std::cout << "Pila (tope primero, T = token): ";
    int mostrados = 0;
    const int limite = 12;
    s.pila().forEach([&mostrados](const Punto& p) {
        if (mostrados < limite) {
            if (p == TOKEN_DECISION) std::cout << "T ";
            else std::cout << p << ' ';
        }
        ++mostrados;
    });
    if (mostrados > limite) std::cout << "... (+" << (mostrados - limite) << ")";
    if (mostrados == 0) std::cout << "vacía";
    std::cout << '\n';
}

void dibujarCuadro(const Laberinto& lab, const Solucionador& s,
                   const std::string& mensaje, const Configuracion& cfg) {
    if (cfg.color) consola::limpiarPantalla(std::cout);
    consola::dibujar(std::cout, lab, &s, cfg.color);
    std::cout << '\n' << mensaje << "\n";
    std::cout << "Pasos: " << s.pasos() << "   Retrocesos: " << s.retrocesos()
              << "   Intersecciones: " << s.intersecciones()
              << "   Tamaño de la pila: " << s.pila().size() << "\n";
    mostrarPila(s);
    if (!cfg.color) std::cout << '\n';
}

// Ejecuta el algoritmo desde `entrada`. Devuelve el estado final.
Solucionador::Estado resolverDesde(Laberinto& lab, Punto entrada,
                                   const Configuracion& cfg) {
    lab.reiniciar();

    if (lab.esSalida(entrada)) {
        lab.marcar(entrada, Laberinto::CAMINO);
        consola::dibujar(std::cout, lab, nullptr, cfg.color);
        std::cout << "\nVaya, ubicaste al ratón en una salida " << entrada
                  << ". Ya tiene su queso, ¡intenta algo diferente la próxima vez!\n";
        return Solucionador::Estado::Encontrada;
    }

    Solucionador s(lab, entrada);
    if (cfg.animar) {
        std::ostringstream inicio;
        inicio << "El ratón entra en " << entrada;
        dibujarCuadro(lab, s, inicio.str(), cfg);
        consola::esperar(cfg.milisegundos * 4);
        while (!s.terminado()) {
            Solucionador::Paso paso = s.paso();
            dibujarCuadro(lab, s, describir(paso), cfg);
            consola::esperar(cfg.milisegundos);
        }
    } else {
        s.resolver();
        consola::dibujar(std::cout, lab, &s, cfg.color);
    }

    std::cout << '\n';
    consola::leyenda(std::cout, cfg.color);
    std::cout << '\n';

    if (s.estado() == Solucionador::Estado::Encontrada) {
        std::vector<Punto> camino = s.camino();
        std::cout << "El ratón encontró la salida en " << s.posicion()
                  << ". ¡Consiguió su queso!\n";
        std::cout << "Largo del camino: " << camino.size() << " celdas   Pasos: "
                  << s.pasos() << "   Retrocesos: " << s.retrocesos()
                  << "   Pila máxima: " << s.pilaMaxima() << "\n";
        std::cout << "Camino:";
        for (std::size_t i = 0; i < camino.size(); ++i) {
            std::cout << (i % 8 == 0 ? "\n  " : " -> ") << camino[i];
        }
        std::cout << '\n';
    } else {
        std::cout << "No hay camino a una salida. El ratón está atrapado.\n";
        std::cout << "Pasos: " << s.pasos() << "   Retrocesos: " << s.retrocesos()
                  << "\n";
    }
    return s.estado();
}

// Pide la entrada hasta que sea valida. Devuelve false si el usuario cancela.
bool pedirEntrada(const Laberinto& lab, Punto& entrada) {
    std::string linea;
    while (true) {
        if (!leerLinea("Coordenada de entrada (fila columna, Enter para cancelar): ", linea)) {
            return false;
        }
        if (linea.find_first_not_of(" \t") == std::string::npos) return false;
        if (!interpretarCoordenada(linea, entrada)) {
            std::cout << "  Escribe dos números, por ejemplo: 4 19\n";
        } else if (!lab.dentro(entrada)) {
            std::cout << "  " << entrada << " está fuera del laberinto.\n";
        } else if (lab.esPared(entrada)) {
            std::cout << "  " << entrada << " es una pared. Elige una celda libre.\n";
        } else {
            return true;
        }
    }
}

bool cargar(Laberinto& lab, const std::string& ruta) {
    std::string error;
    if (!lab.cargarArchivo(ruta, error)) {
        std::cout << "Error: " << error << "\n";
        return false;
    }
    return true;
}

void pausa() {
    std::string linea;
    leerLinea("\nPresiona Enter para volver al menú...", linea);
}

int menu(Laberinto& lab, Configuracion& cfg) {
    while (true) {
        if (cfg.color) consola::limpiarPantalla(std::cout);
        std::cout << "==============================\n"
                     "   LABERINTO CON PILAS\n"
                     "==============================\n\n";
        mostrarResumen(lab, cfg);
        std::cout << "1) Resolver desde una entrada\n"
                     "2) Ver salidas detectadas\n"
                     "3) Cargar otro laberinto\n"
                     "4) Velocidad de animación (actual: ";
        if (cfg.animar) std::cout << cfg.milisegundos << " ms por paso";
        else std::cout << "sin animación";
        std::cout << ")\n"
                     "0) Salir\n\n";

        std::string opcion;
        if (!leerLinea("Opción: ", opcion)) return 0;
        opcion.erase(std::remove_if(opcion.begin(), opcion.end(),
                                    [](unsigned char ch) { return std::isspace(ch); }),
                     opcion.end());

        if (opcion == "1") {
            Punto entrada{};
            if (pedirEntrada(lab, entrada)) {
                resolverDesde(lab, entrada, cfg);
                lab.reiniciar();
                pausa();
            }
        } else if (opcion == "2") {
            mostrarSalidas(lab);
            pausa();
        } else if (opcion == "3") {
            std::string ruta;
            if (leerLinea("Ruta del archivo (ej. mazes/irregular.txt): ", ruta) &&
                !ruta.empty()) {
                Laberinto nuevo;
                std::string error;
                if (nuevo.cargarArchivo(ruta, error)) {
                    lab = nuevo;
                } else {
                    std::cout << "Error: " << error << "\n";
                    pausa();
                }
            }
        } else if (opcion == "4") {
            std::string texto;
            int ms = 0;
            if (leerLinea("Milisegundos por paso (0 = sin animación): ", texto) &&
                aEntero(texto, ms) && ms >= 0) {
                cfg.animar = ms > 0;
                if (ms > 0) cfg.milisegundos = ms;
            } else {
                std::cout << "Valor no válido.\n";
                pausa();
            }
        } else if (opcion == "0") {
            return 0;
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    Configuracion cfg;
    const bool terminalConColor = consola::preparar();
    cfg.color = terminalConColor;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--ayuda" || arg == "-h" || arg == "--help") {
            mostrarAyuda();
            return 0;
        } else if (arg == "--sin-color") {
            cfg.color = false;
        } else if (arg == "--sin-animacion") {
            cfg.animar = false;
        } else if (arg == "--velocidad" && i + 1 < argc) {
            int ms = 0;
            if (!aEntero(argv[++i], ms) || ms < 0) {
                std::cerr << "Velocidad no válida.\n";
                return 1;
            }
            cfg.animar = ms > 0;
            if (ms > 0) cfg.milisegundos = ms;
        } else if (arg == "--entrada" && i + 2 < argc) {
            if (!aEntero(argv[i + 1], cfg.entrada.fila) ||
                !aEntero(argv[i + 2], cfg.entrada.columna)) {
                std::cerr << "La entrada debe ser dos números: --entrada FILA COLUMNA\n";
                return 1;
            }
            cfg.entradaFija = true;
            i += 2;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Opción desconocida: " << arg << "\n\n";
            mostrarAyuda();
            return 1;
        } else {
            cfg.archivo = arg;
        }
    }

    if (cfg.archivo.empty()) cfg.archivo = archivoPorDefecto();

    Laberinto lab;
    if (!cargar(lab, cfg.archivo)) return 1;

    if (cfg.entradaFija) {
        if (!lab.dentro(cfg.entrada) || lab.esPared(cfg.entrada)) {
            std::cerr << "La entrada " << cfg.entrada
                      << " está fuera del laberinto o es una pared.\n";
            return 1;
        }
        Solucionador::Estado fin = resolverDesde(lab, cfg.entrada, cfg);
        return fin == Solucionador::Estado::Encontrada ? 0 : 2;
    }

    return menu(lab, cfg);
}
