// Archivo: UI/interface.h
// Proyecto: Simulador de Planificación de CPU (Equipo 6 - SO UCAB)
// Autor: Franco Luca Medina
// Panel de control en consola: menús, gestión de procesos, ejecución y validación.

#pragma once

#include "Core/algorithms/round_robin.h"
#include "Core/metrics.h"
#include "Core/process.h"

#include <string>
#include <utility>
#include <vector>

class ConsoleInterface {
public:
    ConsoleInterface() = default;

    // Bucle principal del menú hasta que el usuario salga o se cierre stdin.
    void run();

private:
    // Submenús
    void showStatusBar() const;
    void menuProcesses();
    void menuRunSingleAlgorithm();
    void menuCompareAlgorithms();
    void menuSettings();
    void menuExportLastResults();
    void showHelp();

    // Operaciones sobre la lista de procesos
    void loadPresetFile(const std::string& filename, const std::string& label);
    void loadCustomFile();
    void applyLoadResult(const std::string& path, const std::string& label);
    void addProcessManually();
    void editProcessManually();
    void removeProcessManually();
    void generateRandomProcesses();
    void saveProcessesToFile();

    // Simulación y exportación
    void executeAndShow(Scheduler& scheduler, const std::string& label = "");
    void runComparisonSet(const std::vector<std::pair<std::string, int>>& specs,
                          const std::string& comparisonTitle);
    void exportResultsPrompt(const std::vector<SystemMetrics>& results,
                             const std::string& title);

    // Lectura segura de entradas por línea (evita que cin quede en estado de error).
    bool readLine(const std::string& prompt, std::string& out);
    bool readIntInRange(const std::string& prompt, int minVal, int maxVal, int& out);
    bool readIntWithDefault(const std::string& prompt, int defaultVal,
                            int minVal, int maxVal, int& out);
    bool readYesNo(const std::string& prompt, bool defaultYes);
    void waitForEnter();

    // Busca los archivos de prueba en data/, ../data/ o ../../data/.
    static std::string resolvePresetPath(const std::string& filename);

    std::vector<Process> processes_;
    std::string sourceLabel_ = "Sin procesos cargados";
    int quantum_ = RoundRobinScheduler::kDefaultQuantum;
    bool priorityPreemptive_ = true;

    std::vector<SystemMetrics> lastResults_;
    std::string lastResultsTitle_;
    bool inputClosed_ = false;
};