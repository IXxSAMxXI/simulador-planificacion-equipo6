// =============================================================================
//  Archivo     : Core/metrics.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Paola Zambrano (Analista de Rendimiento) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Implementación de las métricas de rendimiento y de la conclusión
//    automática del mejor algoritmo. Ver Core/metrics.h.
// =============================================================================
#include "Core/metrics.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace {

// Redondea a centésimas enteras, con la mitad hacia arriba (igual que
// REDONDEAR de Excel). Se usa para mostrar (formatDecimal) y para COMPARAR, así
// dos promedios que se muestran iguales en pantalla también se tratan como
// iguales.
//
// Corrección (José, 19/12/2026, bitácora fallo 1): un promedio como
// 23/40 = 0,575 no se puede guardar exacto en binario; vale 0,57499999...,
// y al multiplicarlo por 100 queda en 57,4999..., que llround() bajaba a 57
// ("0,57" en vez de "0,58"). Se suma un margen relativo de 1e-12, mucho mayor
// que el error del double y mucho menor que la distancia mínima entre un
// promedio real (k/n) y la mitad (1/(2n)), así que solo corrige esos casos.
long long toHundredths(double value) {
    const double scaled = value * 100.0;
    const double margin = 1e-12 * std::max(1.0, std::fabs(scaled));
    return std::llround(scaled >= 0.0 ? scaled + margin : scaled - margin);
}

// Une nombres en español: "A", "A y B", "A, B y C".
std::string joinNames(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0) out += (i + 1 == names.size()) ? " y " : ", ";
        out += names[i];
    }
    return out;
}

// Compara dos simulaciones con el criterio del mejor algoritmo.
// Devuelve <0 si 'a' es mejor, >0 si 'b' es mejor y 0 si empatan en todo.
int compareByCriterion(const SystemMetrics& a, const SystemMetrics& b) {
    const long long keysA[] = {toHundredths(a.avgWaitingTime),
                               toHundredths(a.avgTurnaroundTime),
                               toHundredths(a.avgResponseTime),
                               a.contextSwitches};
    const long long keysB[] = {toHundredths(b.avgWaitingTime),
                               toHundredths(b.avgTurnaroundTime),
                               toHundredths(b.avgResponseTime),
                               b.contextSwitches};
    for (int i = 0; i < 4; ++i) {
        if (keysA[i] != keysB[i]) return keysA[i] < keysB[i] ? -1 : 1;
    }
    return 0;
}

// Nombre de la métrica número 'level' del criterio (0 = espera, ...).
const char* criterionName(int level) {
    switch (level) {
        case 0: return "espera promedio";
        case 1: return "retorno promedio";
        case 2: return "respuesta promedio";
        case 3: return "cambios de contexto";
        default: return "";
    }
}

// Primer nivel del criterio en el que 'a' y 'b' se diferencian (4 si en ninguno).
int firstDifference(const SystemMetrics& a, const SystemMetrics& b) {
    if (toHundredths(a.avgWaitingTime) != toHundredths(b.avgWaitingTime)) return 0;
    if (toHundredths(a.avgTurnaroundTime) != toHundredths(b.avgTurnaroundTime)) return 1;
    if (toHundredths(a.avgResponseTime) != toHundredths(b.avgResponseTime)) return 2;
    if (a.contextSwitches != b.contextSwitches) return 3;
    return 4;
}

}  // namespace

// -----------------------------------------------------------------------------
//  Métricas de una simulación
// -----------------------------------------------------------------------------
SystemMetrics computeMetrics(const ScheduleResult& result, const std::string& label) {
    if (result.processes.empty()) {
        throw std::invalid_argument("No hay procesos para calcular métricas.");
    }

    SystemMetrics m;
    m.algorithm = label.empty() ? result.algorithm : label;
    m.totalTime = result.totalTime;
    m.busyTime = result.busyTime;
    m.idleTime = result.idleTime;
    m.contextSwitches = result.contextSwitches;

    long long sumTurnaround = 0;
    long long sumWaiting = 0;
    long long sumResponse = 0;

    for (const Process& p : result.processes) {
        if (!p.isFinished() || !p.hasStarted()) {
            throw std::invalid_argument("El proceso " + p.id() +
                                        " no terminó; no se pueden calcular sus métricas.");
        }
        ProcessMetrics pm;
        pm.processId = p.id();
        pm.arrivalTime = p.arrivalTime();
        pm.burstTime = p.burstTime();
        pm.priority = p.priority();
        pm.startTime = p.startTime();
        pm.finishTime = p.finishTime();
        pm.turnaroundTime = pm.finishTime - pm.arrivalTime;
        pm.waitingTime = pm.turnaroundTime - pm.burstTime;
        pm.responseTime = pm.startTime - pm.arrivalTime;

        sumTurnaround += pm.turnaroundTime;
        sumWaiting += pm.waitingTime;
        sumResponse += pm.responseTime;
        m.processes.push_back(pm);
    }

    const double n = static_cast<double>(m.processes.size());
    m.avgTurnaroundTime = static_cast<double>(sumTurnaround) / n;
    m.avgWaitingTime = static_cast<double>(sumWaiting) / n;
    m.avgResponseTime = static_cast<double>(sumResponse) / n;

    // Uso de CPU con el reloj desde 0 (incluye la espera inicial si el primer
    // proceso llega tarde, igual que el Gantt).
    if (m.totalTime > 0) {
        m.cpuUtilization = 100.0 * static_cast<double>(m.busyTime) /
                           static_cast<double>(m.totalTime);
        m.throughput = n / static_cast<double>(m.totalTime);
    }
    return m;
}

// -----------------------------------------------------------------------------
//  Mejor algoritmo
// -----------------------------------------------------------------------------
AlgorithmComparison chooseBestAlgorithm(const std::vector<SystemMetrics>& results) {
    if (results.empty()) {
        throw std::invalid_argument("No hay resultados para comparar.");
    }

    AlgorithmComparison cmp;
    cmp.ranking = results;
    // stable_sort: a igualdad total se respeta el orden en que se ejecutaron.
    std::stable_sort(cmp.ranking.begin(), cmp.ranking.end(),
                     [](const SystemMetrics& a, const SystemMetrics& b) {
                         return compareByCriterion(a, b) < 0;
                     });

    const SystemMetrics& best = cmp.ranking.front();
    for (const SystemMetrics& r : cmp.ranking) {
        if (compareByCriterion(r, best) == 0) cmp.winners.push_back(r.algorithm);
    }

    std::ostringstream text;
    if (cmp.ranking.size() == 1) {
        cmp.decidedBy = "";
        text << "Solo se ejecutó " << best.algorithm << ": espera promedio "
             << formatDecimal(best.avgWaitingTime) << ", retorno promedio "
             << formatDecimal(best.avgTurnaroundTime) << ". Ejecute otro algoritmo "
             << "con los mismos procesos para compararlos.";
    } else if (cmp.winners.size() > 1) {
        cmp.decidedBy = "empate";
        text << "Empate entre " << joinNames(cmp.winners)
             << ": tienen la misma espera promedio (" << formatDecimal(best.avgWaitingTime)
             << "), el mismo retorno promedio (" << formatDecimal(best.avgTurnaroundTime)
             << "), la misma respuesta promedio y los mismos cambios de contexto.";
    } else {
        // Nivel del criterio que separó al primero del segundo.
        const SystemMetrics& second = cmp.ranking[1];
        const int level = firstDifference(best, second);
        cmp.decidedBy = criterionName(level);

        text << "Mejor algoritmo para estos procesos: " << best.algorithm << ". ";
        if (level == 0) {
            text << "Tiene la menor espera promedio (" << formatDecimal(best.avgWaitingTime)
                 << " frente a " << formatDecimal(second.avgWaitingTime) << " de "
                 << second.algorithm << ")";
        } else {
            text << "Empata en espera promedio (" << formatDecimal(best.avgWaitingTime)
                 << ") con " << second.algorithm << " y se desempata por "
                 << cmp.decidedBy << " (";
            if (level == 1) {
                text << formatDecimal(best.avgTurnaroundTime) << " frente a "
                     << formatDecimal(second.avgTurnaroundTime);
            } else if (level == 2) {
                text << formatDecimal(best.avgResponseTime) << " frente a "
                     << formatDecimal(second.avgResponseTime);
            } else {
                text << best.contextSwitches << " frente a " << second.contextSwitches;
            }
            text << ")";
        }
        text << ", con retorno promedio " << formatDecimal(best.avgTurnaroundTime)
             << " y uso de CPU " << formatPercent(best.cpuUtilization) << ".";

        const SystemMetrics& worst = cmp.ranking.back();
        if (toHundredths(worst.avgWaitingTime) != toHundredths(best.avgWaitingTime)) {
            text << " El de mayor espera fue " << worst.algorithm << " ("
                 << formatDecimal(worst.avgWaitingTime) << ").";
        }
    }
    cmp.conclusion = text.str();
    return cmp;
}

// -----------------------------------------------------------------------------
//  Formato
// -----------------------------------------------------------------------------
std::string formatDecimal(double value, char decimalSeparator) {
    // Se redondea primero a centésimas enteras para que, por ejemplo, 2.675
    // no salga como 2,67 por la representación binaria del double.
    const long long hundredths = toHundredths(value);
    const bool negative = hundredths < 0;
    const long long absValue = negative ? -hundredths : hundredths;

    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "%s%lld%c%02lld", negative ? "-" : "",
                  absValue / 100, decimalSeparator, absValue % 100);
    return buffer;
}

std::string formatPercent(double value, char decimalSeparator) {
    return formatDecimal(value, decimalSeparator) + " %";
}

std::string metricsHelp() {
    return
        "Métricas por proceso:\n"
        "  Retorno   = instante de finalización - instante de llegada\n"
        "  Espera    = retorno - ráfaga (tiempo total en la cola de listos)\n"
        "  Respuesta = primera vez en la CPU - instante de llegada\n"
        "Métricas del sistema:\n"
        "  Retorno y espera promedio = suma de los valores / número de procesos\n"
        "  Uso de CPU = tiempo con la CPU ocupada / tiempo total x 100\n"
        "  Cambios de contexto = veces que la CPU pasó de un proceso a otro\n"
        "Mejor algoritmo: menor espera promedio; si empatan, menor retorno,\n"
        "luego menor respuesta y por último menos cambios de contexto.\n";
}
