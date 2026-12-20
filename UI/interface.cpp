// Archivo: UI/interface.cpp
// Proyecto: Simulador de Planificación de CPU (Equipo 6 - SO UCAB)
// Autor: Franco Luca Medina
// Lógica del menú interactivo y conexión con Core, Utils y ResultsDisplay.
//
// Estructura: run() es el menú principal y cada opción tiene su función
// (menuProcesses, menuRunSingleAlgorithm, menuCompareAlgorithms, menuSettings,
// menuExportLastResults, showHelp). Toda entrada se lee por línea con
// readLine/readIntInRange/readYesNo, así un dato mal escrito nunca deja a
// std::cin en estado de error. La simulación la hace Core y la salida en
// pantalla ResultsDisplay; esta clase solo coordina.

#include "UI/interface.h"

#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/sjf.h"
#include "Core/algorithms/srtf.h"
#include "UI/results_display.h"
#include "Utils/file_handler.h"
#include "Utils/process_generator.h"
#include "Utils/result_exporter.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {

// Quita los espacios del principio y del final.
std::string trim(const std::string& text) {
    std::size_t first = 0;
    while (first < text.size() &&
           std::isspace(static_cast<unsigned char>(text[first])) != 0) {
        ++first;
    }
    std::size_t last = text.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(text[last - 1])) != 0) {
        --last;
    }
    return text.substr(first, last - first);
}

// Parsea un int completo: rechaza letras, decimales, sufijos ("4x") y overflow.
bool parseStrictInt(const std::string& raw, int& out) {
    const std::string s = trim(raw);
    if (s.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        const long long value = std::stoll(s, &pos, 10);
        if (pos != s.size()) {
            return false;
        }
        if (value < std::numeric_limits<int>::min() ||
            value > std::numeric_limits<int>::max()) {
            return false;
        }
        out = static_cast<int>(value);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Semilla del generador: entero sin signo de 32 bits, sin signo '-' ni sufijos.
bool parseStrictUint32(const std::string& raw, std::uint32_t& out) {
    const std::string s = trim(raw);
    if (s.empty() || s.front() == '-') {
        return false;
    }
    try {
        std::size_t pos = 0;
        const unsigned long long value = std::stoull(s, &pos, 10);
        if (pos != s.size() || value > std::numeric_limits<std::uint32_t>::max()) {
            return false;
        }
        out = static_cast<std::uint32_t>(value);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Crea la instancia del planificador según el código usado en las comparaciones.
std::unique_ptr<Scheduler> makeScheduler(const std::string& code, int param) {
    if (code == "FCFS")    return std::make_unique<FCFSScheduler>();
    if (code == "SJF")     return std::make_unique<SJFScheduler>();
    if (code == "RR")      return std::make_unique<RoundRobinScheduler>(param);
    if (code == "PRIO_NP") return std::make_unique<PriorityScheduler>(false);
    if (code == "PRIO_P")  return std::make_unique<PriorityScheduler>(true);
    if (code == "SRTF")    return std::make_unique<SRTFScheduler>();
    throw std::invalid_argument("Algoritmo desconocido: " + code);
}

}  // namespace

// Bucle del menú principal: muestra el estado y las 7 opciones hasta que el
// usuario elige 0 o se acaba la entrada (inputClosed_).
void ConsoleInterface::run() {
    ResultsDisplay::initConsole();

    while (!inputClosed_) {
        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner(
            "SIMULADOR DE ALGORITMOS DE PLANIFICACIÓN DE CPU",
            "Sistemas Operativos · UCAB · Equipo 6");

        showStatusBar();

        std::cout << "\n  MENÚ PRINCIPAL\n"
                  << "  ──────────────────────────────────────────────────────────\n"
                  << "   1. Gestionar procesos (archivo, manual, editar, aleatorio)\n"
                  << "   2. Ejecutar un algoritmo (FCFS, SJF, RR, Prioridades, SRTF)\n"
                  << "   3. Comparar algoritmos (tabla, gráficos y conclusión)\n"
                  << "   4. Configurar parámetros (quantum, prioridades, colores)\n"
                  << "   5. Exportar últimos resultados (.txt / .csv)\n"
                  << "   6. Ayuda (métricas, convenciones y formato de archivos)\n"
                  << "   0. Salir\n\n";

        int option = -1;
        if (!readIntInRange("  Seleccione una opción [0-6]: ", 0, 6, option)) {
            break;
        }

        switch (option) {
            case 1: menuProcesses(); break;
            case 2: menuRunSingleAlgorithm(); break;
            case 3: menuCompareAlgorithms(); break;
            case 4: menuSettings(); break;
            case 5: menuExportLastResults(); break;
            case 6: showHelp(); break;
            case 0:
                std::cout << "\n";
                ResultsDisplay::printInfo("Sesión finalizada.");
                return;
            default:
                break;
        }
    }
}

// Barra de estado del menú principal: procesos cargados y su origen, quantum,
// modo de Prioridades y colores.
void ConsoleInterface::showStatusBar() const {
    const std::string prioMode = priorityPreemptive_ ? "Con desalojo" : "Sin desalojo";
    const std::string colorState = ResultsDisplay::colorsEnabled() ? "Activos" : "Desactivados";

    std::cout << "\n  Estado actual:\n"
              << "   • Procesos    : " << processes_.size()
              << " (" << sourceLabel_ << ")\n"
              << "   • Round Robin : quantum = " << quantum_
              << "   |   Prioridades: " << prioMode
              << "   |   Colores: " << colorState << "\n";
}

// Submenú 1 (Gestionar procesos): muestra la lista actual y despacha cada una
// de las 11 opciones a su función.
void ConsoleInterface::menuProcesses() {
    while (!inputClosed_) {
        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("GESTIÓN DE PROCESOS", sourceLabel_);
        ResultsDisplay::showProcessList(processes_, sourceLabel_);

        std::cout << "\n  OPCIONES DE PROCESOS\n"
                  << "  ──────────────────────────────────────────────────────────\n"
                  << "   1. Cargar Conjunto 1 (data/conjunto1.txt)\n"
                  << "   2. Cargar Conjunto 2 (data/conjunto2.txt)\n"
                  << "   3. Cargar Conjunto 3 (data/conjunto3.txt)\n"
                  << "   4. Cargar ejemplo con errores (data/ejemplo_con_errores.txt)\n"
                  << "   5. Cargar archivo desde ruta personalizada\n"
                  << "   6. Agregar proceso manualmente\n"
                  << "   7. Editar un proceso existente\n"
                  << "   8. Eliminar un proceso\n"
                  << "   9. Generar procesos aleatorios\n"
                  << "  10. Guardar lista actual en archivo\n"
                  << "  11. Vaciar lista de procesos\n"
                  << "   0. Volver al menú principal\n\n";

        int option = -1;
        if (!readIntInRange("  Seleccione una opción [0-11]: ", 0, 11, option)) {
            return;
        }

        switch (option) {
            case 1: loadPresetFile("conjunto1.txt", "Conjunto 1"); break;
            case 2: loadPresetFile("conjunto2.txt", "Conjunto 2"); break;
            case 3: loadPresetFile("conjunto3.txt", "Conjunto 3"); break;
            case 4: loadPresetFile("ejemplo_con_errores.txt", "Ejemplo con errores"); break;
            case 5: loadCustomFile(); break;
            case 6: addProcessManually(); break;
            case 7: editProcessManually(); break;
            case 8: removeProcessManually(); break;
            case 9: generateRandomProcesses(); break;
            case 10: saveProcessesToFile(); break;
            case 11:
                if (processes_.empty()) {
                    ResultsDisplay::printInfo("La lista ya está vacía.");
                } else if (readYesNo("  ¿Seguro que desea vaciar todos los procesos? [s/N]: ", false)) {
                    processes_.clear();
                    sourceLabel_ = "Sin procesos cargados";
                    ResultsDisplay::printSuccess("Lista de procesos vaciada.");
                }
                waitForEnter();
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

// Devuelve la primera ruta donde exista el archivo de ejemplo (data/, ../data/,
// ../../data/ o la carpeta actual), para que los conjuntos carguen aunque el
// programa se abra desde bin/ o desde build/. Si no aparece, devuelve data/...
std::string ConsoleInterface::resolvePresetPath(const std::string& filename) {
    const std::vector<std::string> candidates = {
        "data/" + filename,
        "../data/" + filename,
        "../../data/" + filename,
        filename
    };
    for (const auto& candidate : candidates) {
        std::ifstream test(candidate);
        if (test.is_open()) {
            return candidate;
        }
    }
    return "data/" + filename;
}

// Opciones 1-4 del submenú de procesos: carga uno de los archivos de data/.
void ConsoleInterface::loadPresetFile(const std::string& filename,
                                      const std::string& label) {
    applyLoadResult(resolvePresetPath(filename), label);
    waitForEnter();
}

// Opción 5: carga un archivo cuya ruta escribe el usuario. Si no existe tal
// cual, prueba una carpeta arriba (útil al ejecutar desde bin/).
void ConsoleInterface::loadCustomFile() {
    std::string rawPath;
    if (!readLine("  Ruta del archivo de procesos (ej. data/conjunto1.txt): ", rawPath)) {
        return;
    }
    const std::string path = trim(rawPath);
    if (path.empty()) {
        ResultsDisplay::printWarning("Operación cancelada (ruta vacía).");
        waitForEnter();
        return;
    }

    std::string effectivePath = path;
    {
        std::ifstream direct(path);
        if (!direct.is_open()) {
            std::ifstream parent("../" + path);
            if (parent.is_open()) {
                effectivePath = "../" + path;
            }
        }
    }

    applyLoadResult(effectivePath, path);
    waitForEnter();
}

// Lee el archivo con FileHandler y decide qué hacer con el resultado:
//   - archivo que no abre o sin procesos válidos: avisa y deja la lista anterior;
//   - con líneas erróneas: las informa y pregunta si se cargan las válidas;
//   - sin errores: reemplaza la lista y la etiqueta de origen.
void ConsoleInterface::applyLoadResult(const std::string& path,
                                       const std::string& label) {
    const LoadResult res = FileHandler::loadProcesses(path);

    if (!res.fileError.empty()) {
        std::cout << "\n";
        ResultsDisplay::printError(res.fileError);
        return;
    }

    if (!res.errors.empty()) {
        std::cout << "\n";
        ResultsDisplay::printWarning(
            "Se encontraron " + std::to_string(res.errors.size()) +
            " línea(s) con error en \"" + path + "\":");
        std::cout << res.errorReport() << "\n";
    }

    if (!res.hasProcesses()) {
        ResultsDisplay::printError(
            "No se cargó ningún proceso válido. Se mantiene la lista anterior.");
        return;
    }

    if (!res.errors.empty()) {
        const std::string question =
            "  Se leyeron " + std::to_string(res.processes.size()) +
            " proceso(s) válido(s). ¿Desea cargarlos de todos modos? [S/n]: ";
        if (!readYesNo(question, true)) {
            ResultsDisplay::printInfo("Carga cancelada. Se mantiene la lista anterior.");
            return;
        }
    }

    processes_ = res.processes;
    sourceLabel_ = label;
    std::cout << "\n";
    ResultsDisplay::printSuccess(
        "Cargados " + std::to_string(processes_.size()) +
        " proceso(s) desde \"" + path + "\".");
}

// Opción 6: pide ID (sugerido con suggestId), llegada, ráfaga y prioridad.
// ProcessGenerator::addProcess valida todo, incluido el ID repetido.
void ConsoleInterface::addProcessManually() {
    ResultsDisplay::printSectionTitle("Agregar proceso manualmente");
    const std::string suggested = ProcessGenerator::suggestId(processes_, "P");

    std::string rawId;
    if (!readLine("  ID del proceso [Enter = " + suggested + "]: ", rawId)) {
        return;
    }
    const std::string id = trim(rawId).empty() ? suggested : trim(rawId);

    int arrival = 0;
    int burst = 1;
    int priority = 0;
    if (!readIntInRange("  Tiempo de llegada (>= 0): ", 0, GeneratorConfig::kMaxValue, arrival)) {
        return;
    }
    if (!readIntInRange("  Tiempo de ráfaga (>= 1): ", 1, GeneratorConfig::kMaxValue, burst)) {
        return;
    }
    if (!readIntWithDefault("  Prioridad (>= 0, menor = más alta) [Enter = 0]: ",
                            0, 0, GeneratorConfig::kMaxValue, priority)) {
        return;
    }

    const std::string err =
        ProcessGenerator::addProcess(processes_, id, arrival, burst, priority);
    std::cout << "\n";
    if (!err.empty()) {
        ResultsDisplay::printError(err);
    } else {
        if (sourceLabel_ == "Sin procesos cargados") {
            sourceLabel_ = "Entrada manual";
        }
        ResultsDisplay::printSuccess("Proceso \"" + id + "\" agregado.");
    }
    waitForEnter();
}

// Opción 7: busca el proceso por ID y pide los datos nuevos; Enter conserva
// cada valor actual. La validación la hace ProcessGenerator::editProcess.
void ConsoleInterface::editProcessManually() {
    if (processes_.empty()) {
        ResultsDisplay::printWarning("No hay procesos para editar.");
        waitForEnter();
        return;
    }

    ResultsDisplay::printSectionTitle("Editar proceso existente");
    std::string rawTarget;
    if (!readLine("  ID del proceso a editar: ", rawTarget)) {
        return;
    }
    const std::string targetId = trim(rawTarget);

    const auto it = std::find_if(processes_.begin(), processes_.end(),
                                 [&](const Process& p) { return p.id() == targetId; });
    if (it == processes_.end()) {
        ResultsDisplay::printError("No existe un proceso con el ID \"" + targetId + "\".");
        waitForEnter();
        return;
    }

    std::string rawNewId;
    if (!readLine("  Nuevo ID [Enter = " + it->id() + "]: ", rawNewId)) {
        return;
    }
    const std::string newId = trim(rawNewId).empty() ? it->id() : trim(rawNewId);

    int arrival = it->arrivalTime();
    int burst = it->burstTime();
    int priority = it->priority();

    if (!readIntWithDefault("  Nueva llegada [Enter = " + std::to_string(arrival) + "]: ",
                            arrival, 0, GeneratorConfig::kMaxValue, arrival)) {
        return;
    }
    if (!readIntWithDefault("  Nueva ráfaga  [Enter = " + std::to_string(burst) + "]: ",
                            burst, 1, GeneratorConfig::kMaxValue, burst)) {
        return;
    }
    if (!readIntWithDefault("  Nueva prioridad [Enter = " + std::to_string(priority) + "]: ",
                            priority, 0, GeneratorConfig::kMaxValue, priority)) {
        return;
    }

    const std::string err =
        ProcessGenerator::editProcess(processes_, targetId, newId, arrival, burst, priority);
    std::cout << "\n";
    if (!err.empty()) {
        ResultsDisplay::printError(err);
    } else {
        ResultsDisplay::printSuccess("Proceso actualizado.");
    }
    waitForEnter();
}

// Opción 8: quita un proceso por su ID.
void ConsoleInterface::removeProcessManually() {
    if (processes_.empty()) {
        ResultsDisplay::printWarning("No hay procesos para eliminar.");
        waitForEnter();
        return;
    }

    ResultsDisplay::printSectionTitle("Eliminar proceso");
    std::string rawId;
    if (!readLine("  ID del proceso a eliminar: ", rawId)) {
        return;
    }
    const std::string id = trim(rawId);
    const std::string err = ProcessGenerator::removeProcess(processes_, id);
    std::cout << "\n";
    if (!err.empty()) {
        ResultsDisplay::printError(err);
    } else {
        if (processes_.empty()) {
            sourceLabel_ = "Sin procesos cargados";
        }
        ResultsDisplay::printSuccess("Proceso \"" + id + "\" eliminado.");
    }
    waitForEnter();
}

// Opción 9: pide cantidad, rangos, si el primero llega en t = 0 y una semilla
// opcional, y reemplaza la lista con la generada. La semilla queda en la
// etiqueta de origen para poder repetir la misma lista.
void ConsoleInterface::generateRandomProcesses() {
    ResultsDisplay::printSectionTitle("Generación aleatoria de procesos");

    GeneratorConfig cfg;
    if (!readIntWithDefault("  Cantidad de procesos (1-100) [Enter = 5]: ",
                            cfg.count, 1, GeneratorConfig::kMaxCount, cfg.count)) {
        return;
    }
    if (!readIntWithDefault("  Llegada mínima (>= 0) [Enter = 0]: ",
                            cfg.minArrival, 0, GeneratorConfig::kMaxValue, cfg.minArrival)) {
        return;
    }
    if (!readIntWithDefault("  Llegada máxima [Enter = 10]: ",
                            std::max(cfg.maxArrival, cfg.minArrival),
                            cfg.minArrival, GeneratorConfig::kMaxValue, cfg.maxArrival)) {
        return;
    }
    if (!readIntWithDefault("  Ráfaga mínima (>= 1) [Enter = 1]: ",
                            cfg.minBurst, 1, GeneratorConfig::kMaxValue, cfg.minBurst)) {
        return;
    }
    if (!readIntWithDefault("  Ráfaga máxima [Enter = 10]: ",
                            std::max(cfg.maxBurst, cfg.minBurst),
                            cfg.minBurst, GeneratorConfig::kMaxValue, cfg.maxBurst)) {
        return;
    }
    if (!readIntWithDefault("  Prioridad mínima (>= 0) [Enter = 0]: ",
                            cfg.minPriority, 0, GeneratorConfig::kMaxValue, cfg.minPriority)) {
        return;
    }
    if (!readIntWithDefault("  Prioridad máxima [Enter = 5]: ",
                            std::max(cfg.maxPriority, cfg.minPriority),
                            cfg.minPriority, GeneratorConfig::kMaxValue, cfg.maxPriority)) {
        return;
    }
    cfg.firstAtZero = readYesNo("  ¿Forzar que el primer proceso llegue en t = 0? [S/n]: ", true);

    std::unique_ptr<ProcessGenerator> generator;
    while (!inputClosed_) {
        std::string seedRaw;
        if (!readLine("  Semilla fija opcional (Enter = aleatoria): ", seedRaw)) {
            return;
        }
        if (trim(seedRaw).empty()) {
            generator = std::make_unique<ProcessGenerator>();
            break;
        }
        std::uint32_t seedVal = 0;
        if (parseStrictUint32(seedRaw, seedVal)) {
            generator = std::make_unique<ProcessGenerator>(seedVal);
            break;
        }
        ResultsDisplay::printError("Semilla inválida. Ingrese un entero positivo o deje vacío.");
    }
    if (!generator) {
        return;
    }

    const std::string cfgErr = ProcessGenerator::validateConfig(cfg);
    if (!cfgErr.empty()) {
        ResultsDisplay::printError(cfgErr);
        waitForEnter();
        return;
    }

    std::vector<Process> generated;
    const std::string genErr = generator->generate(cfg, generated);
    std::cout << "\n";
    if (!genErr.empty()) {
        ResultsDisplay::printError(genErr);
    } else {
        processes_ = std::move(generated);
        sourceLabel_ = "Aleatorio (semilla " + std::to_string(generator->seed()) + ")";
        ResultsDisplay::printSuccess(
            "Generados " + std::to_string(processes_.size()) +
            " procesos (semilla: " + std::to_string(generator->seed()) + ").");
    }
    waitForEnter();
}

// Opción 10: guarda la lista con FileHandler::saveProcesses (mismo formato
// que se lee).
void ConsoleInterface::saveProcessesToFile() {
    if (processes_.empty()) {
        ResultsDisplay::printWarning("No hay procesos para guardar.");
        waitForEnter();
        return;
    }

    std::string rawPath;
    if (!readLine("  Ruta de salida (ej. data/mi_conjunto.txt): ", rawPath)) {
        return;
    }
    const std::string path = trim(rawPath);
    if (path.empty()) {
        ResultsDisplay::printWarning("Guardado cancelado.");
        waitForEnter();
        return;
    }

    const std::string err = FileHandler::saveProcesses(path, processes_);
    std::cout << "\n";
    if (!err.empty()) {
        ResultsDisplay::printError(err);
    } else {
        ResultsDisplay::printSuccess("Procesos guardados en \"" + path + "\".");
    }
    waitForEnter();
}

// Submenú 2 (Ejecutar un algoritmo): crea el planificador elegido y lo pasa a
// executeAndShow. En Round Robin pide el quantum; el elegido queda como valor
// por defecto.
void ConsoleInterface::menuRunSingleAlgorithm() {
    if (processes_.empty()) {
        std::cout << "\n";
        ResultsDisplay::printWarning("Primero cargue o cree procesos (opción 1).");
        waitForEnter();
        return;
    }

    while (!inputClosed_) {
        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("EJECUTAR UN ALGORITMO", sourceLabel_);

        std::cout << "\n  ALGORITMOS DISPONIBLES\n"
                  << "  ──────────────────────────────────────────────────────────\n"
                  << "   1. FCFS — Primero en llegar, primero en ser atendido\n"
                  << "   2. SJF  — Trabajo más corto primero (no apropiativo)\n"
                  << "   3. Round Robin — Turno rotatorio (quantum actual = " << quantum_ << ")\n"
                  << "   4. Prioridades — Con desalojo (apropiativo, menor = más alta)\n"
                  << "   5. Prioridades — Sin desalojo (no apropiativo, menor = más alta)\n"
                  << "   6. SRTF — Menor tiempo restante primero (SJF apropiativo)\n"
                  << "   0. Volver al menú principal\n\n";

        int option = -1;
        if (!readIntInRange("  Seleccione un algoritmo [0-6]: ", 0, 6, option) || option == 0) {
            return;
        }

        if (option == 1) {
            FCFSScheduler scheduler;
            executeAndShow(scheduler);
        } else if (option == 2) {
            SJFScheduler scheduler;
            executeAndShow(scheduler);
        } else if (option == 3) {
            int chosenQuantum = quantum_;
            while (!inputClosed_) {
                std::string raw;
                if (!readLine("  Quantum para Round Robin [Enter = " +
                                  std::to_string(quantum_) + "]: ",
                              raw)) {
                    return;
                }
                if (trim(raw).empty()) {
                    chosenQuantum = quantum_;
                    break;
                }
                int parsed = 0;
                if (!parseStrictInt(raw, parsed)) {
                    ResultsDisplay::printError("El quantum debe ser un entero mayor que 0.");
                    continue;
                }
                const std::string qErr = RoundRobinScheduler::validateQuantum(parsed);
                if (!qErr.empty()) {
                    ResultsDisplay::printError(qErr);
                    continue;
                }
                chosenQuantum = parsed;
                quantum_ = chosenQuantum;
                break;
            }
            if (inputClosed_) {
                return;
            }
            RoundRobinScheduler scheduler(chosenQuantum);
            executeAndShow(scheduler);
        } else if (option == 4) {
            PriorityScheduler scheduler(true);
            executeAndShow(scheduler);
        } else if (option == 5) {
            PriorityScheduler scheduler(false);
            executeAndShow(scheduler);
        } else if (option == 6) {
            SRTFScheduler scheduler;
            executeAndShow(scheduler);
        }
    }
}

// Simula 'scheduler' sobre la lista, calcula las métricas, las guarda como
// últimos resultados (para exportar) y muestra Gantt, tabla y métricas.
// Después atiende las teclas T (traza), E (exportar) y Enter (volver).
void ConsoleInterface::executeAndShow(Scheduler& scheduler, const std::string& label) {
    try {
        const ScheduleResult result = scheduler.run(processes_);
        const SystemMetrics metrics = computeMetrics(result, label);

        lastResults_ = {metrics};
        lastResultsTitle_ = sourceLabel_ + " — " + metrics.algorithm;

        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("RESULTADO DE LA SIMULACIÓN",
                                    metrics.algorithm + " · " + sourceLabel_);
        ResultsDisplay::showSingleSimulation(result, metrics, false);

        while (!inputClosed_) {
            std::cout << "\n  Acciones: [T] Ver traza de estados  |  "
                         "[E] Exportar (.txt/.csv)  |  [Enter] Volver\n";
            std::string cmd;
            if (!readLine("  Opción: ", cmd)) {
                return;
            }
            const std::string clean = trim(cmd);
            if (clean.empty()) {
                return;
            }
            const char c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(clean.front())));
            if (c == 'T') {
                ResultsDisplay::showStateTrace(result);
            } else if (c == 'E') {
                exportResultsPrompt(lastResults_, lastResultsTitle_);
            } else {
                ResultsDisplay::printWarning("Use T, E o pulse Enter para volver.");
            }
        }
    } catch (const std::invalid_argument& e) {
        std::cout << "\n";
        ResultsDisplay::printError(std::string("Datos inválidos: ") + e.what());
        waitForEnter();
    } catch (const std::exception& e) {
        std::cout << "\n";
        ResultsDisplay::printError(std::string("Error en la simulación: ") + e.what());
        waitForEnter();
    }
}

// Submenú 3 (Comparar): arma la lista de algoritmos según el modo (4
// obligatorios, 8 variantes o personalizada) y llama a runComparisonSet.
void ConsoleInterface::menuCompareAlgorithms() {
    if (processes_.empty()) {
        std::cout << "\n";
        ResultsDisplay::printWarning("Primero cargue o cree procesos (opción 1).");
        waitForEnter();
        return;
    }

    while (!inputClosed_) {
        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("COMPARACIÓN DE ALGORITMOS", sourceLabel_);

        const std::string prioText = priorityPreemptive_ ? "con desalojo" : "sin desalojo";

        std::cout << "\n  MODOS DE COMPARACIÓN\n"
                  << "  ──────────────────────────────────────────────────────────\n"
                  << "   1. Los 4 algoritmos obligatorios\n"
                  << "      (FCFS, SJF, RR q=" << quantum_ << ", Prioridades " << prioText << ")\n"
                  << "   2. Comparación completa — 8 variantes\n"
                  << "      (FCFS, SJF, RR q=2/4/6, Prioridades sin/con desalojo, SRTF)\n"
                  << "   3. Comparación personalizada (elegir algoritmos y quantums)\n"
                  << "   0. Volver al menú principal\n\n";

        int option = -1;
        if (!readIntInRange("  Seleccione una opción [0-3]: ", 0, 3, option) || option == 0) {
            return;
        }

        if (option == 1) {
            const std::vector<std::pair<std::string, int>> specs = {
                {"FCFS", 0},
                {"SJF", 0},
                {"RR", quantum_},
                {priorityPreemptive_ ? "PRIO_P" : "PRIO_NP", 0}
            };
            runComparisonSet(specs, sourceLabel_ + " (4 algoritmos obligatorios)");
        } else if (option == 2) {
            const std::vector<std::pair<std::string, int>> specs = {
                {"FCFS", 0}, {"SJF", 0}, {"RR", 2}, {"RR", 4},
                {"RR", 6}, {"PRIO_NP", 0}, {"PRIO_P", 0}, {"SRTF", 0}
            };
            runComparisonSet(specs, sourceLabel_ + " (8 variantes)");
        } else if (option == 3) {
            std::vector<std::pair<std::string, int>> specs;
            ResultsDisplay::printSectionTitle("Selección personalizada");

            if (readYesNo("  ¿Incluir FCFS? [S/n]: ", true)) {
                specs.emplace_back("FCFS", 0);
            }
            if (readYesNo("  ¿Incluir SJF (no apropiativo)? [S/n]: ", true)) {
                specs.emplace_back("SJF", 0);
            }
            if (readYesNo("  ¿Incluir Round Robin? [S/n]: ", true)) {
                std::string rawQ;
                if (readLine("  Quantums separados por coma [Enter = " +
                                 std::to_string(quantum_) + "]: ",
                             rawQ)) {
                    if (trim(rawQ).empty()) {
                        specs.emplace_back("RR", quantum_);
                    } else {
                        std::string token;
                        for (std::size_t i = 0; i <= rawQ.size(); ++i) {
                            if (i == rawQ.size() || rawQ[i] == ',' || rawQ[i] == ' ') {
                                const std::string clean = trim(token);
                                token.clear();
                                if (clean.empty()) continue;
                                int q = 0;
                                if (parseStrictInt(clean, q) &&
                                    RoundRobinScheduler::validateQuantum(q).empty()) {
                                    specs.emplace_back("RR", q);
                                } else {
                                    ResultsDisplay::printWarning(
                                        "Quantum ignorado: \"" + clean + "\".");
                                }
                            } else {
                                token += rawQ[i];
                            }
                        }
                    }
                }
            }
            if (readYesNo("  ¿Incluir Prioridades (con desalojo)? [S/n]: ", true)) {
                specs.emplace_back("PRIO_P", 0);
            }
            if (readYesNo("  ¿Incluir Prioridades (sin desalojo)? [s/N]: ", false)) {
                specs.emplace_back("PRIO_NP", 0);
            }
            if (readYesNo("  ¿Incluir SRTF (SJF apropiativo)? [S/n]: ", true)) {
                specs.emplace_back("SRTF", 0);
            }

            if (specs.size() < 2) {
                ResultsDisplay::printWarning("Elija al menos 2 algoritmos para comparar.");
                waitForEnter();
                continue;
            }
            runComparisonSet(specs, sourceLabel_ + " (Comparación personalizada)");
        }
    }
}

// Ejecuta cada algoritmo de 'specs' sobre la MISMA lista (el motor trabaja con
// una copia), los ordena con chooseBestAlgorithm y muestra la tabla, los
// gráficos y la conclusión. Después atiende G (Gantt), E (exportar) y Enter.
void ConsoleInterface::runComparisonSet(
    const std::vector<std::pair<std::string, int>>& specs,
    const std::string& comparisonTitle) {
    try {
        std::vector<ScheduleResult> schedules;
        std::vector<SystemMetrics> metricsList;
        schedules.reserve(specs.size());
        metricsList.reserve(specs.size());

        for (const auto& spec : specs) {
            auto scheduler = makeScheduler(spec.first, spec.second);
            ScheduleResult res = scheduler->run(processes_);
            SystemMetrics met = computeMetrics(res);
            schedules.push_back(std::move(res));
            metricsList.push_back(std::move(met));
        }

        const AlgorithmComparison comparison = chooseBestAlgorithm(metricsList);
        lastResults_ = metricsList;
        lastResultsTitle_ = comparisonTitle;

        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("ANÁLISIS COMPARATIVO DE RENDIMIENTO", comparisonTitle);
        ResultsDisplay::showComparison(comparison);

        while (!inputClosed_) {
            std::cout << "\n  Acciones: [G] Ver diagramas de Gantt  |  "
                         "[E] Exportar (.txt/.csv)  |  [Enter] Volver\n";
            std::string cmd;
            if (!readLine("  Opción: ", cmd)) {
                return;
            }
            const std::string clean = trim(cmd);
            if (clean.empty()) {
                return;
            }
            const char c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(clean.front())));
            if (c == 'G') {
                for (const auto& sc : schedules) {
                    ResultsDisplay::showGanttChart(sc);
                }
            } else if (c == 'E') {
                exportResultsPrompt(lastResults_, lastResultsTitle_);
            } else {
                ResultsDisplay::printWarning("Use G, E o pulse Enter para volver.");
            }
        }
    } catch (const std::invalid_argument& e) {
        std::cout << "\n";
        ResultsDisplay::printError(std::string("No se pudo comparar: ") + e.what());
        waitForEnter();
    } catch (const std::exception& e) {
        std::cout << "\n";
        ResultsDisplay::printError(std::string("Error en la comparación: ") + e.what());
        waitForEnter();
    }
}

// Submenú 4 (Configurar): quantum por defecto, modo de Prioridades por defecto
// y colores ANSI.
void ConsoleInterface::menuSettings() {
    while (!inputClosed_) {
        ResultsDisplay::clearScreen();
        ResultsDisplay::printBanner("CONFIGURACIÓN DE PARÁMETROS");

        std::cout << "\n  PARÁMETROS ACTUALES\n"
                  << "  ──────────────────────────────────────────────────────────\n"
                  << "   1. Quantum por defecto de Round Robin (actual: " << quantum_ << ")\n"
                  << "   2. Modo por defecto de Prioridades (actual: "
                  << (priorityPreemptive_ ? "Con desalojo" : "Sin desalojo") << ")\n"
                  << "   3. Activar / desactivar colores ANSI (actual: "
                  << (ResultsDisplay::colorsEnabled() ? "Activos" : "Desactivados") << ")\n"
                  << "   0. Volver al menú principal\n\n";

        int option = -1;
        if (!readIntInRange("  Seleccione una opción [0-3]: ", 0, 3, option) || option == 0) {
            return;
        }

        if (option == 1) {
            while (!inputClosed_) {
                std::string raw;
                if (!readLine("  Nuevo quantum (entero > 0): ", raw)) {
                    return;
                }
                int parsed = 0;
                if (!parseStrictInt(raw, parsed)) {
                    ResultsDisplay::printError("Ingrese un número entero mayor que 0.");
                    continue;
                }
                const std::string err = RoundRobinScheduler::validateQuantum(parsed);
                if (!err.empty()) {
                    ResultsDisplay::printError(err);
                    continue;
                }
                quantum_ = parsed;
                ResultsDisplay::printSuccess("Quantum actualizado a " + std::to_string(quantum_) + ".");
                waitForEnter();
                break;
            }
        } else if (option == 2) {
            priorityPreemptive_ = !priorityPreemptive_;
            ResultsDisplay::printSuccess(
                std::string("Prioridades cambiado a: ") +
                (priorityPreemptive_ ? "Con desalojo." : "Sin desalojo."));
            waitForEnter();
        } else if (option == 3) {
            ResultsDisplay::setColorsEnabled(!ResultsDisplay::colorsEnabled());
            ResultsDisplay::printSuccess(
                std::string("Colores ANSI: ") +
                (ResultsDisplay::colorsEnabled() ? "Activados." : "Desactivados."));
            waitForEnter();
        }
    }
}

// Opción 5 del menú principal: exporta la última simulación o comparación.
void ConsoleInterface::menuExportLastResults() {
    ResultsDisplay::clearScreen();
    ResultsDisplay::printBanner("EXPORTAR RESULTADOS");

    if (lastResults_.empty()) {
        std::cout << "\n";
        ResultsDisplay::printWarning("Primero ejecute un algoritmo o una comparación.");
        waitForEnter();
        return;
    }

    std::cout << "\n  Última corrida: " << lastResultsTitle_
              << " (" << lastResults_.size() << " algoritmo(s))\n\n";
    exportResultsPrompt(lastResults_, lastResultsTitle_);
    waitForEnter();
}

// Pide la ruta y guarda con ResultExporter::save; la extensión (.txt o .csv)
// decide el formato.
void ConsoleInterface::exportResultsPrompt(const std::vector<SystemMetrics>& results,
                                           const std::string& title) {
    std::string rawPath;
    if (!readLine("  Archivo destino (.txt o .csv, ej. reporte.txt): ", rawPath)) {
        return;
    }
    const std::string path = trim(rawPath);
    if (path.empty()) {
        ResultsDisplay::printWarning("Exportación cancelada.");
        return;
    }

    const std::string err = ResultExporter::save(path, results, title);
    if (!err.empty()) {
        ResultsDisplay::printError(err);
    } else {
        ResultsDisplay::printSuccess("Guardado en \"" + path + "\".");
    }
}

// Opción 6: fórmulas de las métricas, criterio del mejor algoritmo,
// convenciones del equipo y formato de los archivos.
void ConsoleInterface::showHelp() {
    ResultsDisplay::clearScreen();
    ResultsDisplay::printBanner("AYUDA Y CONVENCIONES");

    ResultsDisplay::printSectionTitle("Métricas y criterio del mejor algoritmo");
    std::cout << metricsHelp() << "\n";

    ResultsDisplay::printSectionTitle("Convenciones del Equipo 6");
    std::cout
        << "  • Llegadas simultáneas: orden de la lista de entrada.\n"
        << "  • SJF no apropiativo : menor ráfaga; desempate por llegada y luego orden.\n"
        << "  • Round Robin        : si llega uno al agotarse un quantum, entra primero el que llega.\n"
        << "  • Prioridades        : número menor = prioridad más alta (0 máxima).\n"
        << "                         En apropiativo, solo desaloja prioridad estrictamente mayor.\n"
        << "  • SRTF (opcional)    : menor tiempo restante primero.\n";

    ResultsDisplay::printSectionTitle("Formato de archivos");
    std::cout << FileHandler::formatHelp() << "\n";

    waitForEnter();
}

// Lee una línea completa. Si se acaba la entrada (Ctrl+Z, o el fin de un
// archivo redirigido) marca inputClosed_ y todos los menús salen sin colgarse.
bool ConsoleInterface::readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, out)) {
        inputClosed_ = true;
        return false;
    }
    return true;
}

// Pide un entero entre minVal y maxVal; repite la pregunta hasta que sea válido.
bool ConsoleInterface::readIntInRange(const std::string& prompt,
                                      int minVal,
                                      int maxVal,
                                      int& out) {
    while (!inputClosed_) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        int parsed = 0;
        if (!parseStrictInt(raw, parsed)) {
            ResultsDisplay::printError(
                "Entrada inválida. Ingrese un entero entre " +
                std::to_string(minVal) + " y " + std::to_string(maxVal) + ".");
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            ResultsDisplay::printError(
                "Fuera de rango (" + std::to_string(minVal) + " a " +
                std::to_string(maxVal) + ").");
            continue;
        }
        out = parsed;
        return true;
    }
    return false;
}

// Igual que readIntInRange, pero Enter devuelve defaultVal.
bool ConsoleInterface::readIntWithDefault(const std::string& prompt,
                                          int defaultVal,
                                          int minVal,
                                          int maxVal,
                                          int& out) {
    while (!inputClosed_) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        if (trim(raw).empty()) {
            out = defaultVal;
            return true;
        }
        int parsed = 0;
        if (!parseStrictInt(raw, parsed)) {
            ResultsDisplay::printError(
                "Entrada inválida. Ingrese un entero entre " +
                std::to_string(minVal) + " y " + std::to_string(maxVal) + ".");
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            ResultsDisplay::printError(
                "Fuera de rango (" + std::to_string(minVal) + " a " +
                std::to_string(maxVal) + ").");
            continue;
        }
        out = parsed;
        return true;
    }
    return false;
}

// Pregunta S/N (también acepta Y); Enter devuelve defaultYes.
bool ConsoleInterface::readYesNo(const std::string& prompt, bool defaultYes) {
    while (!inputClosed_) {
        std::string raw;
        if (!readLine(prompt, raw)) {
            return false;
        }
        const std::string clean = trim(raw);
        if (clean.empty()) {
            return defaultYes;
        }
        const char c = static_cast<char>(
            std::toupper(static_cast<unsigned char>(clean.front())));
        if (c == 'S' || c == 'Y') return true;
        if (c == 'N') return false;
        ResultsDisplay::printError("Responda con S o N.");
    }
    return false;
}

// Pausa hasta que el usuario pulse Enter (no hace nada si ya no hay entrada).
void ConsoleInterface::waitForEnter() {
    if (inputClosed_) {
        return;
    }
    std::string dummy;
    readLine("\n  Pulse Enter para continuar...", dummy);
}