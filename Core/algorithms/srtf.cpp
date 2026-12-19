// =============================================================================
//  Archivo     : Core/algorithms/srtf.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//
//  Descripción :
//    Implementación de SRTF (Shortest Remaining Time First / SJF apropiativo).
//
//  Estructura de datos: std::vector<Process*> como conjunto de procesos listos.
//  Se selecciona el mínimo con std::min_element usando un orden total
//  (tiempo restante, tiempo de llegada, posición en la lista de entrada), de
//  modo que el resultado no dependa del orden en que se reinsertan procesos
//  desalojados.
//
//  Algoritmo:
//    mientras queden procesos sin terminar:
//        1. admitir en la lista de listos los procesos que ya llegaron
//        2. si hay un proceso en ejecución y el mejor listo tiene tiempo
//           restante estrictamente menor, desalojar al proceso actual
//        3. si la CPU está libre, elegir el mejor listo (u ociosa si no hay)
//        4. ejecutar el proceso actual hasta que termine o hasta la próxima
//           llegada pendiente (único instante en que puede aparecer un proceso
//           con menor tiempo restante)
//
//  Nota: mientras el proceso actual se ejecuta, su tiempo restante disminuye y
//  el de los demás listos permanece constante; por eso ningún proceso que ya
//  estaba listo puede adelantarlo sin una nueva llegada.
//
//  Complejidad: O(n^2) en el peor caso (a lo sumo 2n decisiones y una búsqueda
//  lineal sobre los procesos listos en cada decisión).
// =============================================================================
#include "Core/algorithms/srtf.h"

#include <algorithm>
#include <vector>

void SRTFScheduler::schedule() {
    const Process* base = processes().data();

    // Criterio de selección: menor tiempo restante; si empatan, el que llegó
    // antes; si también llegaron juntos, el primero de la lista de entrada.
    const auto goesFirst = [base](const Process* a, const Process* b) {
        if (a->remainingTime() != b->remainingTime()) {
            return a->remainingTime() < b->remainingTime();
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

        // 2. Un recién llegado con tiempo restante estrictamente menor desaloja al actual.
        if (current != nullptr && !ready.empty()) {
            const Process* best = *std::min_element(ready.begin(), ready.end(), goesFirst);
            if (best->remainingTime() < current->remainingTime()) {
                preempt(*current);
                ready.push_back(current);
                current = nullptr;
            }
        }

        // 3. CPU libre: elegir el proceso con menor tiempo restante (o quedar ociosa).
        if (current == nullptr) {
            if (ready.empty()) {
                idleUntilNextArrival();
                continue;
            }
            auto best = std::min_element(ready.begin(), ready.end(), goesFirst);
            current = *best;
            ready.erase(best);
        }

        // 4. Ejecutar hasta terminar o hasta la próxima llegada pendiente.
        int units = current->remainingTime();
        if (hasPendingArrivals()) {
            units = std::min(units, nextArrivalTime() - now());
        }
        runProcess(*current, units);

        if (current->isFinished()) {
            current = nullptr;
        }
    }
}
