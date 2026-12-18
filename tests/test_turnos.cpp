// =============================================================================
//  Archivo     : tests/test_turnos.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : Samuel Parra (Estratega de Turnos) - Equipo 6
//
//  Descripción :
//    Pruebas automáticas de Round Robin (quantum 2, 4, 6 y casos especiales),
//    Prioridades (no apropiativo y apropiativo) y SRTF (algoritmo opcional).
//    Los resultados esperados se calcularon a mano con los Conjuntos 1 y 2 del
//    enunciado (sección 5.1) y con casos extremos: quantum inválido, cambio
//    dinámico de parámetros, llegada justo al agotar el quantum, un solo
//    proceso, CPU ociosa, empates y desalojo solo por criterio estricto.
//
//    Uso: ejecutar test_turnos. Devuelve 0 si todo pasa y 1 si algo falla.
// =============================================================================
#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/srtf.h"
#include "Core/process.h"
#include "Core/scheduler.h"

#include <cmath>
#include <functional>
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

// -----------------------------------------------------------------------------
//  Mini marco de pruebas (el mismo estilo que tests/test_core.cpp)
// -----------------------------------------------------------------------------
namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const std::string& what) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cout << "    FALLA: " << what << "\n";
    }
}

void checkEq(long long got, long long expected, const std::string& what) {
    check(got == expected, what + " (esperado " + std::to_string(expected) +
                               ", obtenido " + std::to_string(got) + ")");
}

void checkNear(double got, double expected, const std::string& what) {
    check(std::fabs(got - expected) < 1e-9,
          what + " (esperado " + std::to_string(expected) + ", obtenido " +
              std::to_string(got) + ")");
}

template <typename Exception>
void checkThrows(const std::function<void()>& action, const std::string& what) {
    bool thrown = false;
    try {
        action();
    } catch (const Exception&) {
        thrown = true;
    } catch (...) {
    }
    check(thrown, what);
}

void runTest(const std::string& title, const std::function<void()>& test) {
    const int before = g_failures;
    try {
        test();
    } catch (const std::exception& e) {
        ++g_failures;
        std::cout << "    EXCEPCIÓN inesperada: " << e.what() << "\n";
    }
    std::cout << (g_failures == before ? "[ OK ]    " : "[FALLA]   ") << title << "\n";
}

// -----------------------------------------------------------------------------
//  Datos de prueba del enunciado: Process(id, llegada, ráfaga, prioridad)
// -----------------------------------------------------------------------------
std::vector<Process> conjunto1() {
    return {Process("P1", 0, 8, 3), Process("P2", 1, 4, 1),
            Process("P3", 2, 9, 4), Process("P4", 3, 5, 2)};
}

std::vector<Process> conjunto2() {
    return {Process("P1", 0, 10, 2), Process("P2", 2, 3, 1), Process("P3", 4, 6, 3),
            Process("P4", 6, 1, 1), Process("P5", 8, 4, 2)};
}

// Conjunto 3 (propio del Equipo 6, igual a data/conjunto3.txt).
std::vector<Process> conjunto3() {
    return {Process("P1", 0, 3, 2), Process("P2", 0, 3, 1), Process("P3", 9, 2, 3),
            Process("P4", 9, 4, 1), Process("P5", 10, 2, 2), Process("P6", 11, 2, 0)};
}

double averageTurnaround(const ScheduleResult& r) {
    double sum = 0;
    for (const Process& p : r.processes) sum += p.finishTime() - p.arrivalTime();
    return sum / static_cast<double>(r.processes.size());
}

double averageWaiting(const ScheduleResult& r) {
    double sum = 0;
    for (const Process& p : r.processes) sum += p.finishTime() - p.arrivalTime() - p.burstTime();
    return sum / static_cast<double>(r.processes.size());
}

double averageResponse(const ScheduleResult& r) {
    double sum = 0;
    for (const Process& p : r.processes) sum += p.startTime() - p.arrivalTime();
    return sum / static_cast<double>(r.processes.size());
}

std::string ganttString(const ScheduleResult& r) {
    std::string s;
    for (const GanttSlice& g : r.gantt) {
        if (!s.empty()) s += ' ';
        s += g.processId + "[" + std::to_string(g.start) + "-" + std::to_string(g.end) + "]";
    }
    return s;
}

void checkTimes(const ScheduleResult& r, const std::string& id, int start, int finish) {
    const Process* p = r.findProcess(id);
    check(p != nullptr, id + " existe en el resultado");
    if (p == nullptr) return;
    checkEq(p->startTime(), start, id + " inicio");
    checkEq(p->finishTime(), finish, id + " fin");
}

// Cuenta los desalojos (Ejecutando -> Listo) registrados en la traza.
int countPreemptions(const ScheduleResult& r) {
    int n = 0;
    for (const StateEvent& e : r.events) {
        if (e.from == ProcessState::Running && e.to == ProcessState::Ready) ++n;
    }
    return n;
}

}  // namespace

// -----------------------------------------------------------------------------
//  Pruebas
// -----------------------------------------------------------------------------
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "Pruebas del Estratega de Turnos (Round Robin, Prioridades y SRTF)\n\n";

    // ------------------------------- Round Robin -------------------------------
    runTest("Round Robin q=2 - Conjunto 1", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run(conjunto1());
        check(ganttString(r) ==
                  "P1[0-2] P2[2-4] P3[4-6] P1[6-8] P4[8-10] P2[10-12] P3[12-14] "
                  "P1[14-16] P4[16-18] P3[18-20] P1[20-22] P4[22-23] P3[23-26]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 22);
        checkTimes(r, "P2", 2, 12);
        checkTimes(r, "P3", 4, 26);
        checkTimes(r, "P4", 8, 23);
        checkNear(averageTurnaround(r), 19.25, "retorno promedio");
        checkNear(averageWaiting(r), 12.75, "espera promedio");
        checkNear(averageResponse(r), 2.0, "respuesta promedio");
        checkEq(r.totalTime, 26, "tiempo total");
        checkEq(r.idleTime, 0, "CPU ociosa");
        checkEq(r.contextSwitches, 12, "cambios de contexto");
        checkEq(countPreemptions(r), 9, "desalojos");
        check(r.algorithm == "Round Robin (q=2)", "nombre: " + r.algorithm);
    });

    runTest("Round Robin q=2 - Conjunto 2", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run(conjunto2());
        check(ganttString(r) ==
                  "P1[0-2] P2[2-4] P1[4-6] P3[6-8] P2[8-9] P4[9-10] P1[10-12] "
                  "P5[12-14] P3[14-16] P1[16-18] P5[18-20] P3[20-22] P1[22-24]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 24);
        checkTimes(r, "P2", 2, 9);
        checkTimes(r, "P3", 6, 22);
        checkTimes(r, "P4", 9, 10);
        checkTimes(r, "P5", 12, 20);
        checkNear(averageTurnaround(r), 13.0, "retorno promedio");
        checkNear(averageWaiting(r), 8.2, "espera promedio");
        checkNear(averageResponse(r), 1.8, "respuesta promedio");
        checkEq(r.totalTime, 24, "tiempo total");
        checkEq(r.contextSwitches, 12, "cambios de contexto");
        checkEq(countPreemptions(r), 8, "desalojos");
    });

    runTest("Round Robin q=4 - Conjunto 1 (criterio Fase 2)", [] {
        RoundRobinScheduler rr(4);
        const ScheduleResult r = rr.run(conjunto1());
        check(ganttString(r) ==
                  "P1[0-4] P2[4-8] P3[8-12] P4[12-16] P1[16-20] P3[20-24] P4[24-25] P3[25-26]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 20);
        checkTimes(r, "P2", 4, 8);
        checkTimes(r, "P3", 8, 26);
        checkTimes(r, "P4", 12, 25);
        checkNear(averageTurnaround(r), 18.25, "retorno promedio");
        checkNear(averageWaiting(r), 11.75, "espera promedio");
        checkNear(averageResponse(r), 4.5, "respuesta promedio");
        checkEq(r.totalTime, 26, "tiempo total");
        checkEq(r.contextSwitches, 7, "cambios de contexto");
        checkEq(countPreemptions(r), 4, "desalojos");
        check(r.algorithm == "Round Robin (q=4)", "nombre: " + r.algorithm);
    });

    runTest("Round Robin q=4 - Conjunto 2 (criterio Fase 2)", [] {
        RoundRobinScheduler rr(4);
        const ScheduleResult r = rr.run(conjunto2());
        check(ganttString(r) ==
                  "P1[0-4] P2[4-7] P3[7-11] P1[11-15] P4[15-16] P5[16-20] P3[20-22] P1[22-24]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 24);
        checkTimes(r, "P2", 4, 7);
        checkTimes(r, "P3", 7, 22);
        checkTimes(r, "P4", 15, 16);
        checkTimes(r, "P5", 16, 20);
        checkNear(averageTurnaround(r), 13.8, "retorno promedio");
        checkNear(averageWaiting(r), 9.0, "espera promedio");
        checkNear(averageResponse(r), 4.4, "respuesta promedio");
        checkEq(r.totalTime, 24, "tiempo total");
        checkEq(r.contextSwitches, 7, "cambios de contexto");
        checkEq(countPreemptions(r), 3, "desalojos");
    });

    runTest("Round Robin q=6 - Conjunto 1 (criterio Fase 2)", [] {
        RoundRobinScheduler rr(6);
        const ScheduleResult r = rr.run(conjunto1());
        check(ganttString(r) == "P1[0-6] P2[6-10] P3[10-16] P4[16-21] P1[21-23] P3[23-26]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 23);
        checkTimes(r, "P2", 6, 10);
        checkTimes(r, "P3", 10, 26);
        checkTimes(r, "P4", 16, 21);
        checkNear(averageTurnaround(r), 18.5, "retorno promedio");
        checkNear(averageWaiting(r), 12.0, "espera promedio");
        checkNear(averageResponse(r), 6.5, "respuesta promedio");
        checkEq(r.totalTime, 26, "tiempo total");
        checkEq(r.contextSwitches, 5, "cambios de contexto");
        checkEq(countPreemptions(r), 2, "desalojos");
        check(r.algorithm == "Round Robin (q=6)", "nombre: " + r.algorithm);
    });

    runTest("Round Robin q=6 - Conjunto 2 (criterio Fase 2)", [] {
        RoundRobinScheduler rr(6);
        const ScheduleResult r = rr.run(conjunto2());
        check(ganttString(r) == "P1[0-6] P2[6-9] P3[9-15] P4[15-16] P1[16-20] P5[20-24]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 20);
        checkTimes(r, "P2", 6, 9);
        checkTimes(r, "P3", 9, 15);
        checkTimes(r, "P4", 15, 16);
        checkTimes(r, "P5", 20, 24);
        checkNear(averageTurnaround(r), 12.8, "retorno promedio");
        checkNear(averageWaiting(r), 8.0, "espera promedio");
        checkNear(averageResponse(r), 6.0, "respuesta promedio");
        checkEq(r.totalTime, 24, "tiempo total");
        checkEq(r.contextSwitches, 5, "cambios de contexto");
        checkEq(countPreemptions(r), 1, "desalojos");
    });

    runTest("Round Robin q=2 - Conjunto 3 (CPU ociosa y llegadas simultáneas)", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run(conjunto3());
        check(ganttString(r) ==
                  "P1[0-2] P2[2-4] P1[4-5] P2[5-6] IDLE[6-9] P3[9-11] P4[11-13] "
                  "P5[13-15] P6[15-17] P4[17-19]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 5);
        checkTimes(r, "P2", 2, 6);
        checkTimes(r, "P3", 9, 11);
        checkTimes(r, "P4", 11, 19);
        checkTimes(r, "P5", 13, 15);
        checkTimes(r, "P6", 15, 17);
        checkNear(averageTurnaround(r), 34.0 / 6.0, "retorno promedio");
        checkNear(averageWaiting(r), 3.0, "espera promedio");
        checkNear(averageResponse(r), 11.0 / 6.0, "respuesta promedio");
        checkEq(r.totalTime, 19, "tiempo total");
        checkEq(r.busyTime, 16, "CPU ocupada");
        checkEq(r.idleTime, 3, "CPU ociosa");
        checkEq(r.contextSwitches, 8, "cambios de contexto");
    });

    runTest("Round Robin q=4 y q=6 - Conjunto 3 (equivale a FCFS)", [] {
        FCFSScheduler fcfs;
        RoundRobinScheduler rr4(4);
        RoundRobinScheduler rr6(6);
        const ScheduleResult r4 = rr4.run(conjunto3());
        const ScheduleResult r6 = rr6.run(conjunto3());
        const std::string expected =
            "P1[0-3] P2[3-6] IDLE[6-9] P3[9-11] P4[11-15] P5[15-17] P6[17-19]";
        check(ganttString(r4) == expected, "Gantt q=4: " + ganttString(r4));
        check(ganttString(r6) == expected, "Gantt q=6: " + ganttString(r6));
        check(ganttString(r4) == ganttString(fcfs.run(conjunto3())), "igual a FCFS");
        checkNear(averageTurnaround(r4), 32.0 / 6.0, "retorno promedio");
        checkNear(averageWaiting(r4), 16.0 / 6.0, "espera promedio");
        checkNear(averageResponse(r4), 16.0 / 6.0, "respuesta promedio");
        checkEq(r4.contextSwitches, 5, "cambios de contexto");
        checkEq(countPreemptions(r4), 0, "sin desalojos");
    });

    runTest("Round Robin con quantum grande se comporta como FCFS", [] {
        RoundRobinScheduler rr(100);
        FCFSScheduler fcfs;
        check(ganttString(rr.run(conjunto1())) == ganttString(fcfs.run(conjunto1())), "Conjunto 1");
        check(ganttString(rr.run(conjunto2())) == ganttString(fcfs.run(conjunto2())), "Conjunto 2");
        checkEq(countPreemptions(rr.run(conjunto1())), 0, "sin desalojos");
    });

    runTest("Round Robin - quantum inválido y cambio dinámico con setQuantum", [] {
        checkThrows<std::invalid_argument>([] { RoundRobinScheduler rr(0); }, "quantum 0");
        checkThrows<std::invalid_argument>([] { RoundRobinScheduler rr(-3); }, "quantum negativo");
        check(!RoundRobinScheduler::validateQuantum(0).empty(), "validateQuantum(0) da mensaje");
        check(RoundRobinScheduler::validateQuantum(4).empty(), "validateQuantum(4) es válido");
        RoundRobinScheduler rr;
        checkEq(rr.quantum(), RoundRobinScheduler::kDefaultQuantum, "quantum por defecto");
        rr.setQuantum(6);
        checkEq(rr.quantum(), 6, "quantum cambiado a 6");
        check(rr.name() == "Round Robin (q=6)", "nombre actualizado tras setQuantum");
        checkThrows<std::invalid_argument>([&] { rr.setQuantum(0); }, "setQuantum(0) lanza error");
        checkThrows<std::invalid_argument>([&] { rr.setQuantum(-5); }, "setQuantum(-5) lanza error");
        checkEq(rr.quantum(), 6, "quantum anterior se conserva tras error");
        check(ganttString(rr.run(conjunto1())) ==
                  "P1[0-6] P2[6-10] P3[10-16] P4[16-21] P1[21-23] P3[23-26]",
              "simulación usa el nuevo quantum");
    });

    runTest("Round Robin - el que llega al agotarse el quantum va antes que el desalojado", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run({Process("A", 0, 4), Process("B", 2, 2)});
        check(ganttString(r) == "A[0-2] B[2-4] A[4-6]", "Gantt: " + ganttString(r));
    });

    runTest("Round Robin - un solo proceso no se desaloja a sí mismo", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run({Process("Solo", 0, 7)});
        check(ganttString(r) == "Solo[0-7]", "Gantt: " + ganttString(r));
        checkEq(r.contextSwitches, 0, "cambios de contexto");
        checkEq(countPreemptions(r), 0, "desalojos");
    });

    runTest("Round Robin - CPU ociosa al inicio y entre procesos", [] {
        RoundRobinScheduler rr(3);
        const ScheduleResult r =
            rr.run({Process("A", 2, 4), Process("B", 2, 2), Process("C", 12, 1)});
        check(ganttString(r) == "IDLE[0-2] A[2-5] B[5-7] A[7-8] IDLE[8-12] C[12-13]",
              "Gantt: " + ganttString(r));
        checkEq(r.idleTime, 6, "CPU ociosa");
        checkEq(r.busyTime, 7, "CPU ocupada");
    });

    runTest("Round Robin - traza: el desalojado pasa de Ejecutando a Listo", [] {
        RoundRobinScheduler rr(2);
        const ScheduleResult r = rr.run({Process("A", 0, 3), Process("B", 0, 2)});
        check(ganttString(r) == "A[0-2] B[2-4] A[4-5]", "Gantt: " + ganttString(r));
        bool sawPreemption = false;
        for (const StateEvent& e : r.events) {
            if (e.processId == "A" && e.time == 2 && e.from == ProcessState::Running &&
                e.to == ProcessState::Ready) {
                sawPreemption = true;
            }
        }
        check(sawPreemption, "A desalojado en t = 2");
        checkTimes(r, "A", 0, 5);  // el inicio es el PRIMER uso de CPU
    });

    // ------------------------ Prioridad no apropiativa ------------------------
    runTest("Prioridad no apropiativa - Conjunto 1", [] {
        PriorityScheduler prio;
        const ScheduleResult r = prio.run(conjunto1());
        check(ganttString(r) == "P1[0-8] P2[8-12] P4[12-17] P3[17-26]", "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 14.25, "retorno promedio");
        checkNear(averageWaiting(r), 7.75, "espera promedio");
        checkNear(averageResponse(r), 7.75, "respuesta promedio");
        check(!prio.isPreemptive(), "no es apropiativo");
        checkEq(r.contextSwitches, 3, "cambios de contexto");
        checkEq(countPreemptions(r), 0, "sin desalojos");
    });

    runTest("Prioridad no apropiativa - Conjunto 2", [] {
        PriorityScheduler prio(false);
        const ScheduleResult r = prio.run(conjunto2());
        check(ganttString(r) == "P1[0-10] P2[10-13] P4[13-14] P5[14-18] P3[18-24]",
              "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 11.8, "retorno promedio");
        checkNear(averageWaiting(r), 7.0, "espera promedio");
        checkNear(averageResponse(r), 7.0, "respuesta promedio");
        checkEq(r.contextSwitches, 4, "cambios de contexto");
        checkEq(countPreemptions(r), 0, "sin desalojos");
    });

    // -------------------------- Prioridad apropiativa --------------------------
    runTest("Prioridad apropiativa - Conjunto 1", [] {
        PriorityScheduler prio(true);
        const ScheduleResult r = prio.run(conjunto1());
        check(ganttString(r) == "P1[0-1] P2[1-5] P4[5-10] P1[10-17] P3[17-26]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 17);
        checkTimes(r, "P2", 1, 5);
        checkTimes(r, "P3", 17, 26);
        checkTimes(r, "P4", 5, 10);
        checkNear(averageTurnaround(r), 13.0, "retorno promedio");
        checkNear(averageWaiting(r), 6.5, "espera promedio");
        checkNear(averageResponse(r), 4.25, "respuesta promedio");
        checkEq(countPreemptions(r), 1, "desalojos");
        checkEq(r.contextSwitches, 4, "cambios de contexto");
        check(prio.isPreemptive(), "es apropiativo");
    });

    runTest("Prioridad apropiativa - Conjunto 2 (igual prioridad no desaloja)", [] {
        PriorityScheduler prio(true);
        const ScheduleResult r = prio.run(conjunto2());
        // En t = 8 llega P5 (prioridad 2) y P1 también tiene 2: P1 sigue.
        check(ganttString(r) == "P1[0-2] P2[2-5] P1[5-6] P4[6-7] P1[7-14] P5[14-18] P3[18-24]",
              "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 9.6, "retorno promedio");
        checkNear(averageWaiting(r), 4.8, "espera promedio");
        checkNear(averageResponse(r), 4.0, "respuesta promedio");
        checkEq(r.contextSwitches, 6, "cambios de contexto");
        checkEq(countPreemptions(r), 2, "desalojos");
    });

    runTest("Prioridad no apropiativa - Conjunto 3 (llegadas simultáneas y CPU ociosa)", [] {
        PriorityScheduler prio(false);
        const ScheduleResult r = prio.run(conjunto3());
        check(ganttString(r) ==
                  "P2[0-3] P1[3-6] IDLE[6-9] P4[9-13] P6[13-15] P5[15-17] P3[17-19]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 3, 6);
        checkTimes(r, "P2", 0, 3);
        checkTimes(r, "P3", 17, 19);
        checkTimes(r, "P4", 9, 13);
        checkTimes(r, "P5", 15, 17);
        checkTimes(r, "P6", 13, 15);
        checkNear(averageTurnaround(r), 34.0 / 6.0, "retorno promedio");
        checkNear(averageWaiting(r), 3.0, "espera promedio");
        checkNear(averageResponse(r), 3.0, "respuesta promedio");
        checkEq(r.totalTime, 19, "tiempo total");
        checkEq(r.idleTime, 3, "CPU ociosa");
        checkEq(r.contextSwitches, 5, "cambios de contexto");
        checkEq(countPreemptions(r), 0, "sin desalojos");
    });

    runTest("Prioridad apropiativa - Conjunto 3 (P6 desaloja a P4 en t=11)", [] {
        PriorityScheduler prio(true);
        const ScheduleResult r = prio.run(conjunto3());
        check(ganttString(r) ==
                  "P2[0-3] P1[3-6] IDLE[6-9] P4[9-11] P6[11-13] P4[13-15] P5[15-17] P3[17-19]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P4", 9, 15);
        checkTimes(r, "P6", 11, 13);
        checkNear(averageTurnaround(r), 34.0 / 6.0, "retorno promedio");
        checkNear(averageWaiting(r), 3.0, "espera promedio");
        checkNear(averageResponse(r), 16.0 / 6.0, "respuesta promedio");
        checkEq(r.totalTime, 19, "tiempo total");
        checkEq(r.idleTime, 3, "CPU ociosa");
        checkEq(r.contextSwitches, 6, "cambios de contexto");
        checkEq(countPreemptions(r), 1, "un desalojo");
    });

    runTest("Prioridad - cambio dinámico de modalidad (setPreemptive)", [] {
        PriorityScheduler prio(false);
        check(!prio.isPreemptive(), "inicia no apropiativo");
        check(ganttString(prio.run(conjunto1())) == "P1[0-8] P2[8-12] P4[12-17] P3[17-26]",
              "corrida no apropiativa");
        prio.setPreemptive(true);
        check(prio.isPreemptive(), "cambia a apropiativo");
        check(prio.name() == "Prioridad (apropiativo)", "nombre actualizado");
        check(ganttString(prio.run(conjunto1())) == "P1[0-1] P2[1-5] P4[5-10] P1[10-17] P3[17-26]",
              "corrida apropiativa");
    });

    runTest("Prioridad - empates: primero el que llegó antes, luego el de la lista", [] {
        PriorityScheduler prio;
        const ScheduleResult r = prio.run({Process("X", 0, 3, 5), Process("C", 2, 1, 1),
                                           Process("B", 1, 1, 1), Process("A", 1, 1, 1)});
        check(ganttString(r) == "X[0-3] B[3-4] A[4-5] C[5-6]", "Gantt: " + ganttString(r));
    });

    runTest("Prioridad apropiativa - el desalojado conserva su lugar por llegada", [] {
        PriorityScheduler prio(true);
        // A (prio 2) llega en 0, B (prio 2) en 1, U (prio 0) en 2 desaloja a A.
        // Al terminar U, A y B empatan en prioridad: gana A, que llegó antes.
        const ScheduleResult r =
            prio.run({Process("A", 0, 4, 2), Process("B", 1, 2, 2), Process("U", 2, 1, 0)});
        check(ganttString(r) == "A[0-2] U[2-3] A[3-5] B[5-7]", "Gantt: " + ganttString(r));
    });

    runTest("Prioridad - CPU ociosa y un solo proceso", [] {
        PriorityScheduler prio(true);
        const ScheduleResult r = prio.run({Process("A", 3, 2, 1), Process("B", 9, 1, 0)});
        check(ganttString(r) == "IDLE[0-3] A[3-5] IDLE[5-9] B[9-10]", "Gantt: " + ganttString(r));
        const ScheduleResult solo = prio.run({Process("Solo", 0, 5, 3)});
        check(ganttString(solo) == "Solo[0-5]", "Gantt: " + ganttString(solo));
    });

    // ----------------------------- SRTF (opcional) -----------------------------
    runTest("SRTF - Conjunto 1", [] {
        SRTFScheduler srtf;
        const ScheduleResult r = srtf.run(conjunto1());
        check(ganttString(r) == "P1[0-1] P2[1-5] P4[5-10] P1[10-17] P3[17-26]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 17);
        checkTimes(r, "P2", 1, 5);
        checkTimes(r, "P3", 17, 26);
        checkTimes(r, "P4", 5, 10);
        checkNear(averageTurnaround(r), 13.0, "retorno promedio");
        checkNear(averageWaiting(r), 6.5, "espera promedio");
        checkNear(averageResponse(r), 4.25, "respuesta promedio");
        checkEq(r.totalTime, 26, "tiempo total");
        checkEq(r.contextSwitches, 4, "cambios de contexto");
        checkEq(countPreemptions(r), 1, "desalojos");
        check(r.algorithm == "SRTF", "nombre: " + r.algorithm);
        check(srtf.isPreemptive(), "SRTF es apropiativo");
    });

    runTest("SRTF - Conjunto 2 (empate en tiempo restante no desaloja)", [] {
        SRTFScheduler srtf;
        const ScheduleResult r = srtf.run(conjunto2());
        // En t = 8 llega P5 (restante 4) y P3 también tiene restante 4: P3 sigue.
        check(ganttString(r) == "P1[0-2] P2[2-5] P3[5-6] P4[6-7] P3[7-12] P5[12-16] P1[16-24]",
              "Gantt: " + ganttString(r));
        checkTimes(r, "P1", 0, 24);
        checkTimes(r, "P2", 2, 5);
        checkTimes(r, "P3", 5, 12);
        checkTimes(r, "P4", 6, 7);
        checkTimes(r, "P5", 12, 16);
        checkNear(averageTurnaround(r), 8.8, "retorno promedio");
        checkNear(averageWaiting(r), 4.0, "espera promedio");
        checkNear(averageResponse(r), 1.0, "respuesta promedio");
        checkEq(r.totalTime, 24, "tiempo total");
        checkEq(r.contextSwitches, 6, "cambios de contexto");
        checkEq(countPreemptions(r), 2, "desalojos");
    });

    runTest("SRTF - Conjunto 3 (CPU ociosa y empates de tiempo restante)", [] {
        SRTFScheduler srtf;
        const ScheduleResult r = srtf.run(conjunto3());
        check(ganttString(r) ==
                  "P1[0-3] P2[3-6] IDLE[6-9] P3[9-11] P5[11-13] P6[13-15] P4[15-19]",
              "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 28.0 / 6.0, "retorno promedio");
        checkNear(averageWaiting(r), 2.0, "espera promedio");
        checkNear(averageResponse(r), 2.0, "respuesta promedio");
        checkEq(r.totalTime, 19, "tiempo total");
        checkEq(r.busyTime, 16, "CPU ocupada");
        checkEq(r.idleTime, 3, "CPU ociosa");
        checkEq(r.contextSwitches, 5, "cambios de contexto");
        checkEq(countPreemptions(r), 0, "sin desalojos");
    });

    runTest("SRTF - empates de tiempo restante: llegada anterior y orden de lista", [] {
        SRTFScheduler srtf;
        // X corre 0-3 (en t=1 le quedan 2, igual que B y A -> sin desalojo).
        // Al terminar X en t=3 empatan B (llegada 1), A (llegada 1) y C (llegada 2).
        const ScheduleResult r = srtf.run(
            {Process("X", 0, 3), Process("C", 2, 2), Process("B", 1, 2), Process("A", 1, 2)});
        check(ganttString(r) == "X[0-3] B[3-5] A[5-7] C[7-9]", "Gantt: " + ganttString(r));
        checkEq(countPreemptions(r), 0, "sin desalojos por empate");
    });

    runTest("SRTF - el desalojado conserva su lugar por llegada al empatar restante", [] {
        SRTFScheduler srtf;
        // En t=2, A tiene restante 2; llegan B (restante 2) y U (restante 1).
        // U desaloja a A; al terminar U en t=3, A y B empatan con 2 y gana A (llegó en 0).
        const ScheduleResult r =
            srtf.run({Process("A", 0, 4), Process("B", 2, 2), Process("U", 2, 1)});
        check(ganttString(r) == "A[0-2] U[2-3] A[3-5] B[5-7]", "Gantt: " + ganttString(r));
        checkEq(countPreemptions(r), 1, "un desalojo");
    });

    runTest("SRTF - CPU ociosa al inicio y entre procesos, y un solo proceso", [] {
        SRTFScheduler srtf;
        const ScheduleResult r =
            srtf.run({Process("A", 3, 4), Process("B", 4, 1), Process("C", 12, 2)});
        check(ganttString(r) == "IDLE[0-3] A[3-4] B[4-5] A[5-8] IDLE[8-12] C[12-14]",
              "Gantt: " + ganttString(r));
        checkEq(r.idleTime, 7, "CPU ociosa");
        checkEq(r.busyTime, 7, "CPU ocupada");
        checkEq(r.contextSwitches, 3, "cambios de contexto");
        checkEq(countPreemptions(r), 1, "desalojos");
        const ScheduleResult solo = srtf.run({Process("Solo", 0, 5)});
        check(ganttString(solo) == "Solo[0-5]", "Gantt solo: " + ganttString(solo));
        checkEq(solo.contextSwitches, 0, "sin cambios de contexto en proceso único");
    });

    // ----------------------------- Comprobaciones generales --------------------
    runTest("Nombres y descripciones para el menú", [] {
        check(PriorityScheduler(false).name() == "Prioridad (no apropiativo)", "no apropiativo");
        check(PriorityScheduler(true).name() == "Prioridad (apropiativo)", "apropiativo");
        check(!RoundRobinScheduler(1).description().empty(), "descripción RR q=1");
        check(!RoundRobinScheduler(3).description().empty(), "descripción RR q=3");
        check(RoundRobinScheduler(3).isPreemptive(), "RR es apropiativo");
        check(SRTFScheduler().name() == "SRTF", "nombre SRTF");
        check(!SRTFScheduler().description().empty(), "descripción SRTF");
        check(SRTFScheduler().isPreemptive(), "SRTF es apropiativo");
    });

    runTest("Se puede volver a simular y la lista original no cambia", [] {
        const std::vector<Process> original = conjunto1();
        RoundRobinScheduler rr(2);
        SRTFScheduler srtf;
        const std::string first = ganttString(rr.run(original));
        const std::string second = ganttString(rr.run(original));
        const std::string third = ganttString(srtf.run(original));
        check(first == second, "misma simulación RR dos veces");
        check(third == "P1[0-1] P2[1-5] P4[5-10] P1[10-17] P3[17-26]", "SRTF sobre original");
        for (const Process& p : original) {
            check(p.state() == ProcessState::New && p.remainingTime() == p.burstTime(),
                  p.id() + " intacto");
        }
    });

    std::cout << "\n" << (g_checks - g_failures) << " de " << g_checks << " comprobaciones correctas.\n";
    if (g_failures == 0) {
        std::cout << "Todas las pruebas pasaron.\n";
        return 0;
    }
    std::cout << g_failures << " comprobaciones fallaron.\n";
    return 1;
}
