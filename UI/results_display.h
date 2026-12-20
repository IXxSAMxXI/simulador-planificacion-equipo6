// Archivo: UI/results_display.h
// Proyecto: Simulador de Planificación de CPU (Equipo 6 - SO UCAB)
// Autor: Franco Luca Medina
// Manejo de salida en consola: colores ANSI, tablas, Gantt y gráficos.

#pragma once

#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ResultsDisplay {

// Inicializa UTF-8 y colores ANSI en la terminal (en Windows usa Win32).
void initConsole();
void setColorsEnabled(bool enabled) noexcept;
bool colorsEnabled() noexcept;
void clearScreen();

// Helpers de ancho visual en UTF-8 para alinear tablas con tildes.
std::size_t visualWidth(const std::string& utf8);
std::string padRight(const std::string& utf8, std::size_t width);
std::string padLeft(const std::string& utf8, std::size_t width);
std::string centerText(const std::string& utf8, std::size_t width);

// Encabezados y avisos
void printBanner(const std::string& title, const std::string& subtitle = "");
void printSectionTitle(const std::string& title);
void printSuccess(const std::string& message);
void printWarning(const std::string& message);
void printError(const std::string& message);
void printInfo(const std::string& message);

// Vistas principales del panel de resultados
void showProcessList(const std::vector<Process>& processes,
                     const std::string& sourceLabel = "");
void showGanttChart(const ScheduleResult& result);
void showProcessMetricsTable(const SystemMetrics& metrics);
void showSystemMetricsSummary(const SystemMetrics& metrics);
void showStateTrace(const ScheduleResult& result);

void showSingleSimulation(const ScheduleResult& result,
                          const SystemMetrics& metrics,
                          bool includeTrace = false);
void showComparison(const AlgorithmComparison& comparison);

}  // namespace ResultsDisplay