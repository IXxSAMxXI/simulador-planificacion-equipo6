// =============================================================================
//  Archivo     : Core/algorithms/priority.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//
//  Descripción :
//    Implementación de la planificación por prioridades (no apropiativa y
//    apropiativa).
//
//  Estructura de datos: std::vector<Process*> como conjunto de listos; se
//  elige con std::min_element y un criterio de orden total (prioridad,
//  llegada, posición en la lista), así el resultado no depende del orden en
//  que los procesos desalojados vuelven al vector.
//
//  Algoritmo:
//    mientras queden procesos sin terminar:
//        1. agregar a los listos los procesos que ya llegaron
//        2. (apropiativo) si el mejor listo tiene prioridad estrictamente más
//           alta que el que está en ejecución, desalojar a este último
//        3. si la CPU está libre, elegir al mejor listo (u ociosa si no hay)
//        4. ejecutar:
//             - no apropiativo: hasta que termine
//             - apropiativo: hasta que termine o hasta la próxima llegada,
//               que es el único momento en que puede cambiar la decisión
//
//  Complejidad: O(n^2) en el peor caso (una búsqueda lineal por decisión, y
//  hay a lo sumo 2n decisiones).
// =============================================================================
#include "Core/algorithms/priority.h"

#include <algorithm>
#include <vector>

std::string PriorityScheduler::name() const {
    return preemptive_ ? "Prioridad (apropiativo)" : "Prioridad (no apropiativo)";
}

std::string PriorityScheduler::description() const {
    return preemptive_
               ? "Mayor prioridad primero; número menor = más prioridad. Desaloja si "
                 "llega uno más prioritario (apropiativo)."
               : "Mayor prioridad primero; número menor = más prioridad (no apropiativo).";
}

void PriorityScheduler::schedule() {
    const Process* base = processes().data();

    // Criterio de selección: menor número de prioridad; si empatan, el que
    // llegó antes; si también llegaron juntos, el primero de la lista.
    const auto goesFirst = [base](const Process* a, const Process* b) {
        if (a->priority() != b->priority()) {
            return a->priority() < b->priority();
        }
        if (a->arrivalTime() != b->arrivalTime()) {
            return a->arrivalTime() < b->arrivalTime();
        }
        return (a - base) < (b - base);
    };

    std::vector<Process*> ready;  // procesos listos
    Process* current = nullptr;   // proceso que tiene la CPU

    while (!allFinished()) {
        // 1. Los que llegaron hasta ahora pasan a estar listos.
        for (Process* p : admitArrivals()) {
            ready.push_back(p);
        }

        // 2. Apropiativo: un recién llegado más prioritario desaloja al actual.
        if (preemptive_ && current != nullptr && !ready.empty()) {
            const Process* best = *std::min_element(ready.begin(), ready.end(), goesFirst);
            if (best->priority() < current->priority()) {
                preempt(*current);
                ready.push_back(current);
                current = nullptr;
            }
        }

        // 3. CPU libre: se elige al más prioritario (o queda ociosa).
        if (current == nullptr) {
            if (ready.empty()) {
                idleUntilNextArrival();
                continue;
            }
            auto best = std::min_element(ready.begin(), ready.end(), goesFirst);
            current = *best;
            ready.erase(best);
        }

        // 4. Ejecución. En el modo apropiativo solo hasta la próxima llegada.
        int units = current->remainingTime();
        if (preemptive_ && hasPendingArrivals()) {
            units = std::min(units, nextArrivalTime() - now());
        }
        runProcess(*current, units);

        if (current->isFinished()) {
            current = nullptr;
        }
    }
}
