// =============================================================================
//  Archivo     : Core/algorithms/srtf.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    SRTF (Shortest Remaining Time First), versión apropiativa de SJF
//    (algoritmo adicional opcional, FAQ 1 y nivel "Excelente" de la rúbrica).
//
//    Teoría (Tanenbaum y Bos, 2023, §2.5.2; Silberschatz et al., 2018, §5.3.2):
//      - En cada decisión se elige el proceso listo cuyo tiempo de CPU
//        RESTANTE sea el menor.
//      - Si llega un proceso cuya ráfaga inicial es estrictamente menor que el
//        tiempo restante del proceso en ejecución, este último se desaloja
//        (Ejecutando -> Listo) y se despacha al recién llegado.
//      - Es teóricamente óptimo para minimizar el tiempo promedio de espera y
//        de retorno cuando se conocen las ráfagas de antemano.
//      - Al igual que SJF, puede producir inanición en procesos largos si
//        llegan continuamente trabajos cortos.
//
//    Convenciones (coherentes con SJF y Prioridades):
//      1. Gana el menor tiempo restante (remainingTime()).
//      2. Empates de tiempo restante: el que llegó primero; si también
//         llegaron juntos, el que aparece primero en la lista de entrada.
//      3. Solo se desaloja al proceso en ejecución si un proceso listo tiene
//         un tiempo restante ESTRICTAMENTE menor; un empate no causa desalojo.
// =============================================================================
#pragma once

#include "Core/scheduler.h"

#include <string>

class SRTFScheduler : public Scheduler {
public:
    std::string name() const override { return "SRTF"; }
    std::string description() const override {
        return "Menor tiempo restante primero (SJF apropiativo).";
    }
    bool isPreemptive() const override { return true; }

protected:
    void schedule() override;
};
