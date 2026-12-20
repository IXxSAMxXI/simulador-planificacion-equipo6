// Archivo: main.cpp
// Proyecto: Simulador de Planificación de CPU (Equipo 6 - SO UCAB)
// Autor: Franco Luca Medina
// Punto de entrada del simulador.

#include "UI/interface.h"

#include <exception>
#include <iostream>

int main() {
    try {
        ConsoleInterface app;
        app.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR FATAL] " << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "\n[ERROR FATAL] Error inesperado.\n";
        return 1;
    }
}