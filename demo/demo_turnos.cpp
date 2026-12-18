// =============================================================================
//  Archivo     : demo/demo_turnos.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//
//  Descripción :
//    Demostración de Round Robin, Prioridades (no apropiativo y apropiativo) y
//    SRTF con los Conjuntos 1, 2 y 3 del equipo. Muestra el diagrama de Gantt,
//    los tiempos de cada proceso, los cambios de contexto y la traza de
//    estados con los desalojos.
//
//    Uso: demo_turnos [quantum]   (quantum por defecto: 2; típicos: 2, 4, 6)
//
//    Es solo una herramienta de verificación para el equipo: la interfaz
//    oficial está en UI/ y las métricas oficiales en Core/metrics.cpp.
// =============================================================================
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/srtf.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

int parseQuantumArg(const std::string& arg) {
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(arg, &pos);
    } catch (const std::exception&) {
        throw std::invalid_argument("Quantum inválido: \"" + arg +
                                    "\". Debe ser un número entero mayor que 0.");
    }
    if (pos != arg.size()) {
        throw std::invalid_argument("Quantum inválido: \"" + arg +
                                    "\". Ingrese solo un número entero mayor que 0.");
    }
    return value;
}

// Gantt textual: cada tramo ocupa 2 caracteres por unidad de tiempo.
void printGantt(const ScheduleResult& r) {
    std::string bar = "|";
    std::string axis;
    for (const GanttSlice& s : r.gantt) {
        const std::string label = s.isIdle() ? "--" : s.processId;
        const int width = std::max(static_cast<int>(label.size()) + 2, s.duration() * 2);
        const int left = (width - static_cast<int>(label.size())) / 2;
        bar += std::string(static_cast<std::size_t>(left), ' ') + label +
               std::string(static_cast<std::size_t>(width - left) - label.size(), ' ') + "|";

        std::string mark = std::to_string(s.start);
        axis += mark + std::string(static_cast<std::size_t>(width + 1) - mark.size(), ' ');
    }
    axis += std::to_string(r.totalTime);
    std::cout << "  " << bar << "\n  " << axis << "\n";
}

void printTable(const ScheduleResult& r) {
    std::cout << "  " << std::left << std::setw(8) << "Proceso" << std::right << std::setw(8)
              << "Llegada" << std::setw(8) << "Ráfaga" << std::setw(8) << "Inicio" << std::setw(6)
              << "Fin" << std::setw(9) << "Retorno" << std::setw(8) << "Espera" << std::setw(11)
              << "Respuesta" << "\n";
    double sumTurnaround = 0;
    double sumWaiting = 0;
    double sumResponse = 0;
    for (const Process& p : r.processes) {
        const int turnaround = p.finishTime() - p.arrivalTime();
        const int waiting = turnaround - p.burstTime();
        const int response = p.startTime() - p.arrivalTime();
        sumTurnaround += turnaround;
        sumWaiting += waiting;
        sumResponse += response;
        // "Ráfaga" tiene una tilde: se compensa un espacio en la columna.
        std::cout << "  " << std::left << std::setw(8) << p.id() << std::right << std::setw(8)
                  << p.arrivalTime() << std::setw(7) << p.burstTime() << std::setw(8)
                  << p.startTime() << std::setw(6) << p.finishTime() << std::setw(9) << turnaround
                  << std::setw(8) << waiting << std::setw(11) << response << "\n";
    }
    const double n = static_cast<double>(r.processes.size());
    std::cout << std::fixed << std::setprecision(2)
              << "  Promedios -> retorno: " << sumTurnaround / n
              << " | espera: " << sumWaiting / n << " | respuesta: " << sumResponse / n
              << " | CPU ocupada: " << r.busyTime << " de " << r.totalTime << " unidades\n";
}

void simulate(Scheduler& scheduler, const std::string& setName, const std::vector<Process>& set) {
    const ScheduleResult r = scheduler.run(set);
    std::cout << "\n=== " << r.algorithm << " - " << setName << " ===\n";
    std::cout << "  " << scheduler.description() << "\n\n";
    printGantt(r);
    std::cout << "\n";
    printTable(r);
    std::cout << "  Cambios de contexto: " << r.contextSwitches << "\n";
}

void printTrace(const ScheduleResult& r) {
    for (const StateEvent& e : r.events) {
        const bool preemption = e.from == ProcessState::Running && e.to == ProcessState::Ready;
        std::cout << "  t = " << std::setw(2) << e.time << "  " << e.processId << ": "
                  << toString(e.from) << " -> " << toString(e.to)
                  << (preemption ? "   (desalojo)" : "") << "\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // para mostrar tildes en la consola de Windows
#endif
    const std::vector<Process> conjunto1 = {Process("P1", 0, 8, 3), Process("P2", 1, 4, 1),
                                            Process("P3", 2, 9, 4), Process("P4", 3, 5, 2)};
    const std::vector<Process> conjunto2 = {Process("P1", 0, 10, 2), Process("P2", 2, 3, 1),
                                            Process("P3", 4, 6, 3), Process("P4", 6, 1, 1),
                                            Process("P5", 8, 4, 2)};
    const std::vector<Process> conjunto3 = {Process("P1", 0, 3, 2), Process("P2", 0, 3, 1),
                                            Process("P3", 9, 2, 3), Process("P4", 9, 4, 1),
                                            Process("P5", 10, 2, 2), Process("P6", 11, 2, 0)};
    try {
        int quantum = RoundRobinScheduler::kDefaultQuantum;
        if (argc > 1) {
            quantum = parseQuantumArg(argv[1]);
        }
        RoundRobinScheduler rr(quantum);  // lanza invalid_argument si q <= 0
        PriorityScheduler prioNp(false);
        PriorityScheduler prioAp(true);
        SRTFScheduler srtf;

        for (Scheduler* s : std::vector<Scheduler*>{&rr, &prioNp, &prioAp, &srtf}) {
            simulate(*s, "Conjunto 1", conjunto1);
            simulate(*s, "Conjunto 2", conjunto2);
            simulate(*s, "Conjunto 3", conjunto3);
        }

        std::cout << "\n=== Traza de estados (" << rr.name() << " - Conjunto 1) ===\n";
        printTrace(rr.run(conjunto1));
        std::cout << "\n=== Traza de estados (" << prioAp.name() << " - Conjunto 1) ===\n";
        printTrace(prioAp.run(conjunto1));
        std::cout << "\n=== Traza de estados (" << srtf.name() << " - Conjunto 2) ===\n";
        printTrace(srtf.run(conjunto2));
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
