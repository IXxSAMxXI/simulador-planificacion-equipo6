// =============================================================================
//  Archivo     : Core/metrics.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : Paola Zambrano (Analista de Rendimiento) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Calcula las métricas de rendimiento del enunciado a partir del
//    ScheduleResult que devuelve Scheduler::run():
//
//      Por proceso
//        - Tiempo de retorno   = finalización - llegada
//        - Tiempo de espera    = retorno - ráfaga
//        - Tiempo de respuesta = primera ejecución - llegada
//      Del sistema
//        - Retorno promedio, espera promedio (y respuesta promedio)
//        - Uso de CPU = tiempo ocupado / tiempo total x 100
//        - Cambios de contexto (métrica adicional)
//
//    También compara varios algoritmos ejecutados sobre los MISMOS procesos
//    y elige el mejor con un criterio fijo y documentado (ver
//    chooseBestAlgorithm), para la conclusión automática del Panel de
//    Resultados.
//
//    Todos los valores se guardan como double sin redondear; el redondeo a
//    dos decimales se hace solo al mostrarlos (formatDecimal), para que los
//    promedios no acumulen errores de redondeo.
// =============================================================================
#pragma once

#include "Core/scheduler.h"

#include <string>
#include <vector>

// -----------------------------------------------------------------------------
//  Métricas de un proceso.
// -----------------------------------------------------------------------------
struct ProcessMetrics {
    std::string processId;
    int arrivalTime = 0;   // llegada
    int burstTime = 0;     // ráfaga
    int priority = 0;
    int startTime = 0;     // primera vez que usó la CPU
    int finishTime = 0;    // instante en que terminó
    int turnaroundTime = 0;  // retorno   = finishTime - arrivalTime
    int waitingTime = 0;     // espera    = turnaroundTime - burstTime
    int responseTime = 0;    // respuesta = startTime - arrivalTime
};

// -----------------------------------------------------------------------------
//  Métricas de una simulación completa (un algoritmo sobre un conjunto).
// -----------------------------------------------------------------------------
struct SystemMetrics {
    std::string algorithm;                    // nombre del algoritmo, ej. "RR (q=4)"
    std::vector<ProcessMetrics> processes;    // mismo orden que la entrada

    double avgTurnaroundTime = 0.0;  // retorno promedio
    double avgWaitingTime = 0.0;     // espera promedio
    double avgResponseTime = 0.0;    // respuesta promedio
    double cpuUtilization = 0.0;     // porcentaje, de 0 a 100

    int totalTime = 0;          // instante en que termina el último proceso
    int busyTime = 0;           // unidades con la CPU ocupada
    int idleTime = 0;           // unidades con la CPU ociosa
    int contextSwitches = 0;    // cambios de contexto
    double throughput = 0.0;    // procesos terminados por unidad de tiempo
};

// Calcula todas las métricas de una simulación. 'label' reemplaza el nombre
// del algoritmo si no está vacío (útil para distinguir "RR (q=2)" de
// "RR (q=4)"). Lanza std::invalid_argument si el resultado no tiene procesos
// o si algún proceso no terminó (el motor nunca lo devuelve así).
SystemMetrics computeMetrics(const ScheduleResult& result, const std::string& label = "");

// -----------------------------------------------------------------------------
//  Comparación entre algoritmos y conclusión automática.
//
//  Criterio del "mejor algoritmo" (definido por la Analista de Rendimiento):
//    1. Menor tiempo de ESPERA promedio. Es la métrica que el planificador
//       controla directamente: la ráfaga de cada proceso es fija, así que lo
//       único que cambia de un algoritmo a otro es cuánto espera en la cola.
//    2. Si empatan: menor tiempo de RETORNO promedio.
//    3. Si siguen empatados: menor tiempo de RESPUESTA promedio (mejor
//       interactividad).
//    4. Si siguen empatados: MENOS cambios de contexto (menos sobrecarga real
//       para el sistema operativo).
//    5. Si todo es igual: se declara empate entre ellos.
//  Dos valores se consideran iguales si coinciden a dos decimales, que es la
//  precisión con la que se muestran.
// -----------------------------------------------------------------------------
struct AlgorithmComparison {
    std::vector<SystemMetrics> ranking;  // de mejor a peor según el criterio
    std::vector<std::string> winners;    // 1 nombre, o varios si hay empate total
    std::string decidedBy;               // métrica que decidió, ej. "espera promedio"
    std::string conclusion;              // texto listo para mostrar en la interfaz
};

// Ordena los resultados con el criterio de arriba y redacta la conclusión.
// Lanza std::invalid_argument si 'results' está vacío.
AlgorithmComparison chooseBestAlgorithm(const std::vector<SystemMetrics>& results);

// -----------------------------------------------------------------------------
//  Utilidades de formato (las usa results_display.cpp).
// -----------------------------------------------------------------------------

// Número con exactamente dos decimales. Por defecto usa coma decimal, como en
// la hoja de Excel en español: 15.25 -> "15,25".
std::string formatDecimal(double value, char decimalSeparator = ',');

// Porcentaje con dos decimales: 84.2105 -> "84,21 %".
std::string formatPercent(double value, char decimalSeparator = ',');

// Explicación corta de cada métrica, para una sección de ayuda o el manual.
std::string metricsHelp();
