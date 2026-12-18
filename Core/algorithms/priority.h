// =============================================================================
//  Archivo     : Core/algorithms/priority.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Planificación por prioridades, en dos variantes:
//      - no apropiativa: el proceso elegido usa la CPU hasta terminar;
//      - apropiativa: si llega un proceso con prioridad MÁS ALTA que el que
//        está en ejecución, este se desaloja y vuelve a la cola de listos.
//
//    Teoría (Tanenbaum y Bos, 2023, §2.5.3; Silberschatz et al., 2018, §5.3.4):
//      - Cada proceso tiene una prioridad; se ejecuta el listo de mayor
//        prioridad.
//      - Problema: inanición de los procesos de baja prioridad. Solución
//        habitual: envejecimiento (aging), que no pide el enunciado.
//
//    Convenciones (acordadas por el equipo):
//      1. Número MENOR = prioridad MÁS ALTA (0 es la máxima).
//      2. Empates de prioridad: el que llegó primero; si también llegaron
//         juntos, el que aparece primero en la lista de entrada.
//      3. Apropiativo: solo se desaloja si el que llega tiene prioridad
//         ESTRICTAMENTE más alta; con la misma prioridad no hay desalojo.
// =============================================================================
#pragma once

#include "Core/scheduler.h"

#include <string>

class PriorityScheduler : public Scheduler {
public:
    // preemptive = false: no apropiativo (por defecto); true: apropiativo.
    explicit PriorityScheduler(bool preemptive = false) : preemptive_(preemptive) {}

    // Permite cambiar entre modo no apropiativo y apropiativo antes de simular.
    void setPreemptive(bool preemptive) noexcept { preemptive_ = preemptive; }

    std::string name() const override;
    std::string description() const override;
    bool isPreemptive() const override { return preemptive_; }

protected:
    void schedule() override;

private:
    bool preemptive_;
};
