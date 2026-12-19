// =============================================================================
//  Archivo     : Core/algorithms/round_robin.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Round Robin (turno rotatorio). Apropiativo.
//
//    Teoría (Tanenbaum y Bos, 2023, §2.5.3; Silberschatz et al., 2018, cap. 5):
//      - Hay una cola de listos FIFO (circular).
//      - A cada proceso se le asigna un intervalo de tiempo fijo, el quantum.
//      - Si el proceso termina antes de agotar el quantum, libera la CPU.
//      - Si agota el quantum sin terminar, se le desaloja (Ejecutando -> Listo)
//        y pasa al final de la cola.
//      - Quantum muy grande: se comporta como FCFS. Quantum muy pequeño:
//        demasiados cambios de contexto.
//
//    Convenciones (acordadas por el equipo):
//      1. Llegadas simultáneas: en el orden de la lista de entrada.
//      2. Si un proceso llega en el mismo instante en que otro agota su
//         quantum, el que llega entra a la cola ANTES que el desalojado.
//      3. Si al agotar el quantum no hay nadie más en la cola, el proceso
//         sigue en la CPU (no hay desalojo ni cambio de contexto).
// =============================================================================
#pragma once

#include "Core/scheduler.h"

#include <string>

class RoundRobinScheduler : public Scheduler {
public:
    // Quantum por defecto si la interfaz no pide otro.
    static constexpr int kDefaultQuantum = 2;

    // Lanza std::invalid_argument si el quantum no es mayor que 0.
    explicit RoundRobinScheduler(int quantum = kDefaultQuantum);

    // Valida un quantum sin crear el objeto: "" si es válido o el mensaje de
    // error. Útil para la interfaz (pedir el quantum al usuario).
    static std::string validateQuantum(int quantum);

    int quantum() const noexcept { return quantum_; }

    // Cambia el quantum dinámicamente antes de ejecutar (FAQ 8).
    // Lanza std::invalid_argument si quantum <= 0 sin modificar el valor actual.
    void setQuantum(int quantum);

    std::string name() const override;
    std::string description() const override;
    bool isPreemptive() const override { return true; }

protected:
    void schedule() override;

private:
    int quantum_;
};
