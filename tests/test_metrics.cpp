// =============================================================================
//  Archivo     : tests/test_metrics.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Paola Zambrano (Analista de Rendimiento) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Pruebas automáticas de Core/metrics.cpp.
//
//    1. FCFS y SJF (motor real) con los Conjuntos 1, 2 y 3: promedios,
//       uso de CPU y métricas por proceso contra los valores del README y de
//       docs/formato_archivos.md.
//    2. Round Robin (q = 2, 4, 6; convención A) y Prioridades (con y sin
//       desalojo): se comparan TODAS las filas de docs/round_robin_esperado.csv
//       y docs/prioridades_esperado.csv (calculados por el Guardián con un
//       script independiente) contra lo que calcula metrics.cpp.
//       Como round_robin.cpp y priority.cpp todavía no están en main, aquí
//       se usan versiones MÍNIMAS de referencia, solo para generar un
//       ScheduleResult con desalojos y probar las métricas. No reemplazan
//       los archivos del Estratega de Turnos.
//    3. Criterio del mejor algoritmo: orden, desempates, empate total y texto.
//    4. Formato a dos decimales y errores.
//
//  Uso: test_metrics [carpeta_raíz_del_proyecto]
// =============================================================================
#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/sjf.h"
#include "Core/metrics.h"
#include "Utils/file_handler.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef PROJECT_DIR
#define PROJECT_DIR "."
#endif

namespace {

int g_checks = 0;
int g_failures = 0;
std::string g_root = PROJECT_DIR;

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
    check(std::fabs(got - expected) < 0.005,  // igualdad a dos decimales
          what + " (esperado " + formatDecimal(expected) + ", obtenido " +
              formatDecimal(got) + ")");
}

void runTest(const std::string& title, const std::function<void()>& test) {
    const int before = g_failures;
    try {
        test();
    } catch (const std::exception& e) {
        ++g_failures;
        std::cout << "    FALLA: excepción inesperada: " << e.what() << "\n";
    }
    std::cout << (g_failures == before ? "[OK]    " : "[FALLA] ") << title << "\n";
}

std::vector<Process> loadSet(const std::string& name) {
    LoadResult r = FileHandler::loadProcesses(g_root + "/data/" + name);
    if (!r.fileError.empty() || !r.errors.empty()) {
        throw std::runtime_error("No se pudo leer " + name + ": " + r.fileError);
    }
    return r.processes;
}

// -----------------------------------------------------------------------------
//  Planificadores MÍNIMOS de referencia (solo para estas pruebas).
// -----------------------------------------------------------------------------

// Round Robin, convención A: lo que llega al terminar un quantum entra a la
// cola antes que el proceso desalojado. Si nadie espera, el proceso sigue.
class ReferenceRoundRobin : public Scheduler {
public:
    explicit ReferenceRoundRobin(int quantum) : quantum_(quantum) {}
    std::string name() const override { return "RR (q=" + std::to_string(quantum_) + ")"; }
    bool isPreemptive() const override { return true; }

protected:
    void schedule() override {
        std::deque<Process*> queue;
        Process* current = nullptr;
        while (!allFinished()) {
            for (Process* p : admitArrivals()) queue.push_back(p);
            if (current == nullptr) {
                if (queue.empty()) {
                    idleUntilNextArrival();
                    continue;
                }
                current = queue.front();
                queue.pop_front();
            }
            runProcess(*current, std::min(quantum_, current->remainingTime()));
            for (Process* p : admitArrivals()) queue.push_back(p);  // convención A
            if (current->isFinished()) {
                current = nullptr;
            } else if (!queue.empty()) {
                preempt(*current);
                queue.push_back(current);
                current = nullptr;
            }  // si la cola está vacía, el mismo proceso sigue con la CPU
        }
    }

private:
    int quantum_;
};

// Prioridades (número menor = más alta). Desempate: el que llegó primero y,
// si llegaron juntos, el primero de la entrada. Con desalojo, solo una
// prioridad ESTRICTAMENTE más alta quita la CPU.
class ReferencePriority : public Scheduler {
public:
    explicit ReferencePriority(bool preemptive) : preemptive_(preemptive) {}
    std::string name() const override {
        return preemptive_ ? "Prioridades (con desalojo)" : "Prioridades (sin desalojo)";
    }
    bool isPreemptive() const override { return preemptive_; }

protected:
    void schedule() override {
        std::vector<Process*> ready;
        std::map<const Process*, std::size_t> inputOrder;
        for (std::size_t i = 0; i < processes().size(); ++i) inputOrder[&processes()[i]] = i;
        auto better = [&](const Process* a, const Process* b) {
            if (a->priority() != b->priority()) return a->priority() < b->priority();
            if (a->arrivalTime() != b->arrivalTime()) return a->arrivalTime() < b->arrivalTime();
            return inputOrder[a] < inputOrder[b];
        };

        Process* current = nullptr;
        while (!allFinished()) {
            for (Process* p : admitArrivals()) ready.push_back(p);
            if (current != nullptr && preemptive_ && !ready.empty()) {
                auto best = std::min_element(ready.begin(), ready.end(), better);
                if ((*best)->priority() < current->priority()) {
                    preempt(*current);
                    ready.push_back(current);
                    current = nullptr;
                }
            }
            if (current == nullptr) {
                if (ready.empty()) {
                    idleUntilNextArrival();
                    continue;
                }
                auto best = std::min_element(ready.begin(), ready.end(), better);
                current = *best;
                ready.erase(best);
            }
            int units = current->remainingTime();
            if (preemptive_ && hasPendingArrivals()) {
                units = std::min(units, nextArrivalTime() - now());
            }
            runProcess(*current, units);
            if (current->isFinished()) current = nullptr;
        }
    }

private:
    bool preemptive_;
};

// -----------------------------------------------------------------------------
//  Lectura de los CSV del Guardián (separador ';', primera línea = cabecera).
// -----------------------------------------------------------------------------
using Row = std::map<std::string, std::string>;

std::vector<Row> readCsv(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("No se pudo abrir " + path);
    auto split = [](const std::string& line) {
        std::vector<std::string> out;
        std::string cell;
        std::istringstream ss(line);
        while (std::getline(ss, cell, ';')) {
            if (!cell.empty() && cell.back() == '\r') cell.pop_back();
            out.push_back(cell);
        }
        return out;
    };
    std::string line;
    std::getline(in, line);
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // BOM
    const std::vector<std::string> header = split(line);
    std::vector<Row> rows;
    while (std::getline(in, line)) {
        if (line.empty() || line == "\r") continue;
        std::vector<std::string> cells = split(line);
        Row row;
        for (std::size_t i = 0; i < header.size() && i < cells.size(); ++i) row[header[i]] = cells[i];
        rows.push_back(row);
    }
    return rows;
}

// Compara cada fila esperada con la métrica calculada del mismo proceso.
void compareRows(const std::vector<Row>& rows, const SystemMetrics& m, const std::string& tag) {
    int matched = 0;
    for (const Row& row : rows) {
        const std::string id = row.at("ID");
        auto it = std::find_if(m.processes.begin(), m.processes.end(),
                               [&](const ProcessMetrics& pm) { return pm.processId == id; });
        if (it == m.processes.end()) {
            check(false, tag + " " + id + " no aparece en las métricas");
            continue;
        }
        ++matched;
        checkEq(it->startTime, std::stoi(row.at("Inicio")), tag + " " + id + " inicio");
        checkEq(it->finishTime, std::stoi(row.at("Fin")), tag + " " + id + " fin");
        checkEq(it->turnaroundTime, std::stoi(row.at("Retorno")), tag + " " + id + " retorno");
        checkEq(it->waitingTime, std::stoi(row.at("Espera")), tag + " " + id + " espera");
        checkEq(it->responseTime, std::stoi(row.at("Respuesta")), tag + " " + id + " respuesta");
    }
    checkEq(matched, static_cast<long long>(m.processes.size()), tag + " filas cotejadas");
}

// Construye un SystemMetrics a mano para probar el criterio.
SystemMetrics fake(const std::string& name, double wait, double turn, double resp, int cs) {
    SystemMetrics m;
    m.algorithm = name;
    m.avgWaitingTime = wait;
    m.avgTurnaroundTime = turn;
    m.avgResponseTime = resp;
    m.contextSwitches = cs;
    m.cpuUtilization = 100.0;
    return m;
}

}  // namespace

// -----------------------------------------------------------------------------
int main(int argc, char* argv[]) {
    if (argc > 1) g_root = argv[1];
    std::cout << "Pruebas de métricas (Core/metrics.cpp)\n\n";

    // ---------- 1. FCFS y SJF con el motor real ----------
    runTest("FCFS Conjunto 1: promedios 15,25 / 8,75 y métricas por proceso", [] {
        FCFSScheduler fcfs;
        SystemMetrics m = computeMetrics(fcfs.run(loadSet("conjunto1.txt")));
        checkNear(m.avgTurnaroundTime, 15.25, "retorno promedio");
        checkNear(m.avgWaitingTime, 8.75, "espera promedio");
        checkNear(m.avgResponseTime, 8.75, "respuesta promedio (= espera en no apropiativo)");
        checkNear(m.cpuUtilization, 100.0, "uso de CPU");
        // P3: llega 2, ráfaga 9, ejecuta 12-21 -> retorno 19, espera 10, respuesta 10
        checkEq(m.processes[2].turnaroundTime, 19, "P3 retorno");
        checkEq(m.processes[2].waitingTime, 10, "P3 espera");
        checkEq(m.processes[2].responseTime, 10, "P3 respuesta");
        check(m.algorithm == "FCFS", "nombre del algoritmo");
    });

    runTest("SJF Conjunto 1: promedios 14,25 / 7,75", [] {
        SJFScheduler sjf;
        SystemMetrics m = computeMetrics(sjf.run(loadSet("conjunto1.txt")));
        checkNear(m.avgTurnaroundTime, 14.25, "retorno promedio");
        checkNear(m.avgWaitingTime, 7.75, "espera promedio");
    });

    runTest("FCFS y SJF Conjunto 2: 13,20 / 8,40 y 11,40 / 6,60", [] {
        FCFSScheduler fcfs;
        SJFScheduler sjf;
        SystemMetrics a = computeMetrics(fcfs.run(loadSet("conjunto2.txt")));
        SystemMetrics b = computeMetrics(sjf.run(loadSet("conjunto2.txt")));
        checkNear(a.avgTurnaroundTime, 13.20, "FCFS retorno promedio");
        checkNear(a.avgWaitingTime, 8.40, "FCFS espera promedio");
        checkNear(b.avgTurnaroundTime, 11.40, "SJF retorno promedio");
        checkNear(b.avgWaitingTime, 6.60, "SJF espera promedio");
    });

    runTest("SJF Conjunto 3: CPU ociosa 6-9, uso de CPU 84,21 %", [] {
        SJFScheduler sjf;
        SystemMetrics m = computeMetrics(sjf.run(loadSet("conjunto3.txt")));
        checkEq(m.totalTime, 19, "tiempo total");
        checkEq(m.busyTime, 16, "tiempo ocupado");
        checkEq(m.idleTime, 3, "tiempo ocioso");
        checkNear(m.cpuUtilization, 84.2105, "uso de CPU");
        check(formatPercent(m.cpuUtilization) == "84,21 %", "uso de CPU formateado");
        checkNear(m.throughput, 6.0 / 19.0, "rendimiento (procesos por unidad)");
    });

    // ---------- 2. RR y Prioridades contra los CSV del Guardián ----------
    runTest("Round Robin q = 2, 4, 6 (convención A) = docs/round_robin_esperado.csv", [] {
        const std::vector<Row> all = readCsv(g_root + "/docs/round_robin_esperado.csv");
        int groups = 0;
        for (const char* set : {"conjunto1.txt", "conjunto2.txt", "conjunto3.txt"}) {
            for (int q : {2, 4, 6}) {
                std::vector<Row> rows;
                for (const Row& r : all) {
                    const std::string conv = r.at("Convencion");
                    if (r.at("Conjunto") == set && std::stoi(r.at("Quantum")) == q &&
                        (conv == "A" || conv == "A=B" || conv == "A = B")) {
                        rows.push_back(r);
                    }
                }
                if (rows.empty()) continue;
                ReferenceRoundRobin rr(q);
                SystemMetrics m = computeMetrics(rr.run(loadSet(set)));
                compareRows(rows, m, std::string(set) + " q=" + std::to_string(q));
                ++groups;
            }
        }
        checkEq(groups, 9, "combinaciones conjunto/quantum cotejadas");
    });

    runTest("Round Robin q = 4 Conjunto 1: 18,25 / 11,75 / 4,50 y 7 cambios", [] {
        ReferenceRoundRobin rr(4);
        SystemMetrics m = computeMetrics(rr.run(loadSet("conjunto1.txt")));
        checkNear(m.avgTurnaroundTime, 18.25, "retorno promedio");
        checkNear(m.avgWaitingTime, 11.75, "espera promedio");
        checkNear(m.avgResponseTime, 4.50, "respuesta promedio");
        checkEq(m.contextSwitches, 7, "cambios de contexto");
    });

    runTest("Prioridades con y sin desalojo = docs/prioridades_esperado.csv", [] {
        const std::vector<Row> all = readCsv(g_root + "/docs/prioridades_esperado.csv");
        int groups = 0;
        for (const char* set : {"conjunto1.txt", "conjunto2.txt", "conjunto3.txt"}) {
            for (bool preemptive : {false, true}) {
                const std::string mode = preemptive ? "Con desalojo" : "Sin desalojo";
                std::vector<Row> rows;
                for (const Row& r : all) {
                    if (r.at("Conjunto") == set && r.at("Modalidad") == mode &&
                        r.at("Prioridad_mas_alta") == "menor") {
                        rows.push_back(r);
                    }
                }
                if (rows.empty()) continue;
                ReferencePriority pr(preemptive);
                SystemMetrics m = computeMetrics(pr.run(loadSet(set)));
                compareRows(rows, m, std::string(set) + " " + mode);
                ++groups;
            }
        }
        checkEq(groups, 6, "combinaciones conjunto/modalidad cotejadas");
    });

    runTest("Prioridades con desalojo Conjunto 2: 9,60 / 4,80 / 4,00", [] {
        ReferencePriority pr(true);
        SystemMetrics m = computeMetrics(pr.run(loadSet("conjunto2.txt")));
        checkNear(m.avgTurnaroundTime, 9.60, "retorno promedio");
        checkNear(m.avgWaitingTime, 4.80, "espera promedio");
        checkNear(m.avgResponseTime, 4.00, "respuesta promedio");
        checkEq(m.contextSwitches, 6, "cambios de contexto");
    });

    // ---------- 3. Criterio del mejor algoritmo ----------
    runTest("Mejor algoritmo Conjunto 2 (4 algoritmos reales y de referencia)", [] {
        const std::vector<Process> set = loadSet("conjunto2.txt");
        FCFSScheduler fcfs;
        SJFScheduler sjf;
        ReferenceRoundRobin rr(4);
        ReferencePriority pr(true);
        AlgorithmComparison c = chooseBestAlgorithm({computeMetrics(fcfs.run(set)),
                                                     computeMetrics(sjf.run(set)),
                                                     computeMetrics(rr.run(set)),
                                                     computeMetrics(pr.run(set))});
        // Espera: Prioridades 4,80 < SJF 6,60 < FCFS 8,40 < RR 9,00
        check(c.winners.size() == 1 && c.winners[0] == "Prioridades (con desalojo)", "ganador");
        check(c.decidedBy == "espera promedio", "métrica que decide");
        check(c.ranking[1].algorithm == "SJF", "segundo lugar SJF");
        check(c.ranking.back().algorithm == "RR (q=4)", "último lugar RR");
        check(c.conclusion.find("4,80 frente a 6,60") != std::string::npos,
              "la conclusión cita las cifras: " + c.conclusion);
        std::cout << "        " << c.conclusion << "\n";
    });

    runTest("Desempate por retorno, respuesta y cambios de contexto", [] {
        AlgorithmComparison c1 = chooseBestAlgorithm(
            {fake("A", 5.0, 12.0, 3.0, 4), fake("B", 5.0, 11.0, 3.0, 4)});
        check(c1.winners[0] == "B" && c1.decidedBy == "retorno promedio", "por retorno");
        AlgorithmComparison c2 = chooseBestAlgorithm(
            {fake("A", 5.0, 11.0, 3.0, 4), fake("B", 5.0, 11.0, 2.5, 4)});
        check(c2.winners[0] == "B" && c2.decidedBy == "respuesta promedio", "por respuesta");
        AlgorithmComparison c3 = chooseBestAlgorithm(
            {fake("A", 5.0, 11.0, 3.0, 9), fake("B", 5.0, 11.0, 3.0, 4)});
        check(c3.winners[0] == "B" && c3.decidedBy == "cambios de contexto", "por cambios");
        // 5,004 y 5,001 se muestran iguales (5,00): no deben desempatar por espera.
        AlgorithmComparison c4 = chooseBestAlgorithm(
            {fake("A", 5.004, 11.0, 3.0, 4), fake("B", 5.001, 12.0, 3.0, 4)});
        check(c4.winners[0] == "A" && c4.decidedBy == "retorno promedio",
              "igualdad a dos decimales");
    });

    runTest("Empate total y un solo algoritmo", [] {
        AlgorithmComparison c = chooseBestAlgorithm(
            {fake("SJF", 7.75, 14.25, 7.75, 3), fake("Prioridades", 7.75, 14.25, 7.75, 3),
             fake("FCFS", 8.75, 15.25, 8.75, 3)});
        check(c.winners.size() == 2, "dos ganadores");
        check(c.decidedBy == "empate", "decidido por empate");
        check(c.conclusion.find("SJF y Prioridades") != std::string::npos, "nombres en el texto");
        AlgorithmComparison one = chooseBestAlgorithm({fake("FCFS", 8.75, 15.25, 8.75, 3)});
        check(one.winners.size() == 1 && one.conclusion.find("Solo se ejecutó") == 0,
              "un solo algoritmo");
    });

    // ---------- 4. Formato y errores ----------
    runTest("Formato a dos decimales", [] {
        check(formatDecimal(15.25) == "15,25", "15,25");
        check(formatDecimal(8.4) == "8,40", "8,40");
        check(formatDecimal(5.0 + 2.0 / 3.0) == "5,67", "5,67");
        check(formatDecimal(2.675) == "2,68", "2,68 (redondeo correcto)");
        check(formatDecimal(0.0) == "0,00", "0,00");
        check(formatDecimal(100.0, '.') == "100.00", "punto decimal opcional");
        check(formatPercent(100.0) == "100,00 %", "porcentaje");
    });

    // Bitácora, fallo 1: promedios k/n que terminan en 5 en la tercera cifra y
    // no tienen representación binaria exacta (por ejemplo, con 40 u 80
    // procesos) se redondeaban hacia abajo. Se comparan con el redondeo exacto
    // "mitad hacia arriba" (el de Excel) en todos los k/n con n <= 100.
    runTest("Redondeo de promedios k/n igual a Excel (n <= 100)", [] {
        check(formatDecimal(23.0 / 40.0) == "0,58", "23/40 = 0,575 -> 0,58");
        check(formatDecimal(41.0 / 40.0) == "1,03", "41/40 = 1,025 -> 1,03");
        check(formatDecimal(343.0 / 40.0) == "8,58", "343/40 = 8,575 -> 8,58");
        check(formatDecimal(-23.0 / 40.0) == "-0,58", "negativo simétrico");
        long long differences = 0;
        std::string firstBad;
        for (long long n = 1; n <= 100; ++n) {
            for (long long k = 0; k <= n * 200; ++k) {
                const long long exact = (200 * k + n) / (2 * n);  // centésimas exactas
                std::string expected = std::to_string(exact / 100) + ",";
                expected += static_cast<char>('0' + (exact % 100) / 10);
                expected += static_cast<char>('0' + exact % 10);
                if (formatDecimal(static_cast<double>(k) / static_cast<double>(n)) != expected) {
                    if (differences++ == 0) {
                        firstBad = std::to_string(k) + "/" + std::to_string(n);
                    }
                }
            }
        }
        checkEq(differences, 0, "promedios mal redondeados (primero: " +
                                    (firstBad.empty() ? std::string("ninguno") : firstBad) + ")");
    });

    runTest("Errores: sin procesos o sin resultados", [] {
        bool threw = false;
        try { computeMetrics(ScheduleResult{}); } catch (const std::invalid_argument&) { threw = true; }
        check(threw, "computeMetrics con resultado vacío lanza invalid_argument");
        threw = false;
        try { chooseBestAlgorithm({}); } catch (const std::invalid_argument&) { threw = true; }
        check(threw, "chooseBestAlgorithm sin resultados lanza invalid_argument");
    });

    std::cout << "\nResultado: " << (g_checks - g_failures) << " de " << g_checks
              << " comprobaciones correctas.\n";
    return g_failures == 0 ? 0 : 1;
}
