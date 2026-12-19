// =============================================================================
//  Archivo     : Core/algorithms/round_robin.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//
//  Descripción :
//    Implementación de Round Robin.
//
//  Estructura de datos: std::queue<Process*> como cola de listos (FIFO).
//
//  Algoritmo:
//    mientras queden procesos sin terminar:
//        1. pasar a la cola los procesos que ya llegaron
//        2. si nadie tiene la CPU:
//             - cola vacía: CPU ociosa hasta la próxima llegada
//             - si no: tomar el proceso del frente
//        3. ejecutarlo min(quantum, tiempo restante) unidades
//        4. si terminó, la CPU queda libre
//        5. si no terminó:
//             - admitir primero a los que llegaron durante su turno
//               (incluido el instante en que agotó el quantum)
//             - si hay otros esperando, desalojarlo y ponerlo al final
//             - si no hay nadie más, sigue con otro quantum
//
//  El motor cuenta los cambios de contexto, guarda el primer uso de CPU
//  (tiempo de respuesta) y une tramos seguidos del mismo proceso en el Gantt.
//
//  Complejidad: O(B / q + n) turnos, donde B es la suma de ráfagas.
// =============================================================================
#include "Core/algorithms/round_robin.h"

#include <algorithm>
#include <queue>
#include <stdexcept>

RoundRobinScheduler::RoundRobinScheduler(int quantum) : quantum_(kDefaultQuantum) {
    setQuantum(quantum);
}

void RoundRobinScheduler::setQuantum(int quantum) {
    const std::string error = validateQuantum(quantum);
    if (!error.empty()) {
        throw std::invalid_argument(error);
    }
    quantum_ = quantum;
}

std::string RoundRobinScheduler::validateQuantum(int quantum) {
    if (quantum <= 0) {
        return "El quantum debe ser un entero mayor que 0 (se recibió " +
               std::to_string(quantum) + ").";
    }
    return "";
}

std::string RoundRobinScheduler::name() const {
    return "Round Robin (q=" + std::to_string(quantum_) + ")";
}

std::string RoundRobinScheduler::description() const {
    return "Turno rotatorio con quantum de " + std::to_string(quantum_) +
           (quantum_ == 1 ? " unidad (apropiativo)." : " unidades (apropiativo).");
}

void RoundRobinScheduler::schedule() {
    std::queue<Process*> readyQueue;  // cola de listos (FIFO)
    Process* current = nullptr;       // proceso que tiene la CPU

    const auto enqueueArrivals = [&]() {
        for (Process* p : admitArrivals()) {
            readyQueue.push(p);
        }
    };

    while (!allFinished()) {
        // 1. Los que llegaron hasta ahora entran al final de la cola.
        enqueueArrivals();

        // 2. Si la CPU está libre, se toma el siguiente de la cola.
        if (current == nullptr) {
            if (readyQueue.empty()) {
                idleUntilNextArrival();
                continue;
            }
            current = readyQueue.front();
            readyQueue.pop();
        }

        // 3. Un turno: hasta un quantum, o menos si termina antes.
        const int units = std::min(quantum_, current->remainingTime());
        runProcess(*current, units);

        // 4. Terminó su ráfaga: la CPU queda libre.
        if (current->isFinished()) {
            current = nullptr;
            continue;
        }

        // 5. Agotó el quantum. Los que llegaron mientras tanto van primero.
        enqueueArrivals();
        if (!readyQueue.empty()) {
            preempt(*current);
            readyQueue.push(current);
            current = nullptr;
        }
        // Si nadie espera, conserva la CPU para el siguiente quantum.
    }
}
