// =============================================================================
//  Archivo     : Utils/process_generator.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Creación de procesos para la simulación:
//      - Manual: agregar, editar y quitar procesos de una lista, validando
//        cada dato y que el ID no se repita (lo usa el Panel de Control).
//      - Aleatoria: generar N procesos con <random> dentro de rangos que
//        elige el usuario. Con una semilla fija se obtiene siempre la misma
//        lista, lo que permite repetir una prueba o una demostración.
//
//    Ninguna función lanza excepciones por datos del usuario: todas devuelven
//    "" si la operación se hizo o un mensaje de error en español.
// =============================================================================
#pragma once

#include "Core/process.h"

#include <cstdint>
#include <random>
#include <string>
#include <vector>

// -----------------------------------------------------------------------------
//  Parámetros de la generación aleatoria (rangos cerrados [mín, máx]).
// -----------------------------------------------------------------------------
struct GeneratorConfig {
    int count = 5;            // cantidad de procesos (1 a kMaxCount)
    int minArrival = 0;       // llegada mínima (>= 0)
    int maxArrival = 10;      // llegada máxima
    int minBurst = 1;         // ráfaga mínima (>= 1)
    int maxBurst = 10;        // ráfaga máxima
    int minPriority = 0;      // prioridad mínima (>= 0)
    int maxPriority = 5;      // prioridad máxima
    bool firstAtZero = true;  // el primer proceso llega en t = 0 (evita IDLE inicial)
    std::string idPrefix = "P";  // los ID serán P1, P2, P3...

    static constexpr int kMaxCount = 100;    // límite para que tablas y Gantt sean legibles
    static constexpr int kMaxValue = 10000;  // límite de llegada, ráfaga y prioridad
};

class ProcessGenerator {
public:
    // Generador con semilla aleatoria (cada ejecución da una lista distinta).
    ProcessGenerator();

    // Generador con semilla fija (la misma semilla da la misma lista en el
    // mismo compilador; MSVC y Clang pueden dar listas distintas).
    explicit ProcessGenerator(std::uint32_t seed);

    // Semilla en uso, para mostrarla y poder repetir la generación.
    std::uint32_t seed() const noexcept { return seed_; }

    // Revisa los parámetros. Devuelve "" si son válidos o el mensaje de error.
    static std::string validateConfig(const GeneratorConfig& config);

    // Genera la lista en 'out' (reemplaza su contenido). Los procesos quedan
    // ordenados por llegada y numerados en ese orden: P1 llega primero.
    // Devuelve "" o el mensaje de error (y entonces 'out' no cambia).
    std::string generate(const GeneratorConfig& config, std::vector<Process>& out);

    // ---------------- Creación manual (Panel de Control) ----------------

    // Agrega un proceso al final de la lista. Valida los datos y que el ID no
    // exista. Devuelve "" o el mensaje de error.
    static std::string addProcess(std::vector<Process>& list, const std::string& id,
                                  int arrivalTime, int burstTime, int priority = 0);

    // Reemplaza los datos del proceso con ID 'id' (el nuevo ID puede ser otro,
    // mientras no lo use un proceso distinto). Conserva su posición.
    static std::string editProcess(std::vector<Process>& list, const std::string& id,
                                   const std::string& newId, int arrivalTime,
                                   int burstTime, int priority);

    // Quita el proceso con ID 'id'. Devuelve "" o el mensaje de error.
    static std::string removeProcess(std::vector<Process>& list, const std::string& id);

    // Propone el siguiente ID libre con el prefijo dado: si existen P1 y P2,
    // devuelve "P3". Sirve para sugerir un ID al crear procesos a mano.
    static std::string suggestId(const std::vector<Process>& list,
                                 const std::string& prefix = "P");

private:
    std::uint32_t seed_;
    std::mt19937 engine_;
};
