// =============================================================================
//  Archivo     : tests/test_utils.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//
//  Descripción :
//    Pruebas automáticas de Utils/file_handler y Utils/process_generator:
//      - lectura de los archivos data/conjunto1-3.txt y su simulación con
//        FCFS y SJF (resultados esperados calculados a mano),
//      - formatos aceptados (espacios, comas, punto y coma, CRLF, BOM,
//        comentarios, fila de títulos, prioridad omitida),
//      - entradas inválidas: cada error se informa con su línea y el
//        programa sigue (criterio de la Fase 2),
//      - guardar y volver a leer una lista,
//      - creación manual y generación aleatoria de procesos,
//      - exportación de resultados a .txt y .csv (Utils/result_exporter).
//
//    Uso: test_utils [carpeta_de_datos]. Por omisión busca la carpeta data
//    del proyecto. Devuelve 0 si todo pasa y 1 si algo falla.
// =============================================================================
#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/sjf.h"
#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"
#include "Utils/file_handler.h"
#include "Utils/process_generator.h"
#include "Utils/result_exporter.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifndef DATA_DIR
#define DATA_DIR "data"  // CMake define la ruta absoluta; build.bat usa la relativa
#endif

// -----------------------------------------------------------------------------
//  Mini marco de pruebas (el mismo estilo de tests/test_core.cpp)
// -----------------------------------------------------------------------------
namespace {

int g_checks = 0;
int g_failures = 0;
std::string g_dataDir = DATA_DIR;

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
          what + " (esperado " + std::to_string(expected) + ", obtenido " +
              std::to_string(got) + ")");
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
//  Ayudas
// -----------------------------------------------------------------------------
std::string dataFile(const std::string& name) { return g_dataDir + "/" + name; }

LoadResult parseText(const std::string& text) {
    std::istringstream in(text);
    return FileHandler::parseProcesses(in);
}

// Primer error de la carga (o "" si no hubo) para revisar el mensaje.
std::string firstError(const LoadResult& r) {
    return r.errors.empty() ? std::string() : r.errors.front().message;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Lista en texto "P1(0,8,3) P2(1,4,1)" para comparar contenidos.
std::string listString(const std::vector<Process>& list) {
    std::string s;
    for (const Process& p : list) {
        if (!s.empty()) s += ' ';
        s += p.id() + "(" + std::to_string(p.arrivalTime()) + "," +
             std::to_string(p.burstTime()) + "," + std::to_string(p.priority()) + ")";
    }
    return s;
}

std::string ganttString(const ScheduleResult& r) {
    std::string s;
    for (const GanttSlice& g : r.gantt) {
        if (!s.empty()) s += ' ';
        s += g.processId + "[" + std::to_string(g.start) + "-" + std::to_string(g.end) + "]";
    }
    return s;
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

double cpuUsage(const ScheduleResult& r) {
    return 100.0 * r.busyTime / static_cast<double>(r.totalTime);
}

// Carga un archivo de data/ y comprueba que no tenga errores.
std::vector<Process> loadOk(const std::string& name) {
    const LoadResult r = FileHandler::loadProcesses(dataFile(name));
    check(r.ok(), name + " se lee sin errores: " + r.errorReport());
    return r.processes;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc > 1) g_dataDir = argv[1];
    std::cout << "Pruebas de archivos y generación de procesos (Utils)\n"
              << "Carpeta de datos: " << g_dataDir << "\n\n";

    // =========================================================================
    //  Conjuntos de prueba en data/
    // =========================================================================
    runTest("conjunto1.txt: datos del enunciado", [] {
        const std::vector<Process> list = loadOk("conjunto1.txt");
        check(listString(list) == "P1(0,8,3) P2(1,4,1) P3(2,9,4) P4(3,5,2)",
              "contenido: " + listString(list));
    });

    runTest("conjunto2.txt: datos del enunciado", [] {
        const std::vector<Process> list = loadOk("conjunto2.txt");
        check(listString(list) == "P1(0,10,2) P2(2,3,1) P3(4,6,3) P4(6,1,1) P5(8,4,2)",
              "contenido: " + listString(list));
    });

    runTest("conjunto1.txt simulado = valores verificados del README", [] {
        const std::vector<Process> list = loadOk("conjunto1.txt");
        if (list.empty()) return;
        FCFSScheduler fcfs;
        SJFScheduler sjf;
        const ScheduleResult a = fcfs.run(list);
        const ScheduleResult b = sjf.run(list);
        checkNear(averageTurnaround(a), 15.25, "FCFS retorno promedio");
        checkNear(averageWaiting(a), 8.75, "FCFS espera promedio");
        checkNear(averageTurnaround(b), 14.25, "SJF retorno promedio");
        checkNear(averageWaiting(b), 7.75, "SJF espera promedio");
    });

    runTest("conjunto2.txt simulado = valores verificados del README", [] {
        const std::vector<Process> list = loadOk("conjunto2.txt");
        if (list.empty()) return;
        FCFSScheduler fcfs;
        SJFScheduler sjf;
        const ScheduleResult a = fcfs.run(list);
        const ScheduleResult b = sjf.run(list);
        checkNear(averageTurnaround(a), 13.20, "FCFS retorno promedio");
        checkNear(averageWaiting(a), 8.40, "FCFS espera promedio");
        checkNear(averageTurnaround(b), 11.40, "SJF retorno promedio");
        checkNear(averageWaiting(b), 6.60, "SJF espera promedio");
    });

    runTest("conjunto3.txt: 6 procesos con ociosidad, llegadas simultáneas y empates", [] {
        const std::vector<Process> list = loadOk("conjunto3.txt");
        check(listString(list) ==
                  "P1(0,3,2) P2(0,3,1) P3(9,2,3) P4(9,4,1) P5(10,2,2) P6(11,2,0)",
              "contenido: " + listString(list));
    });

    runTest("conjunto3.txt con FCFS (valores calculados a mano)", [] {
        const std::vector<Process> list = loadOk("conjunto3.txt");
        if (list.empty()) return;
        FCFSScheduler fcfs;
        const ScheduleResult r = fcfs.run(list);
        check(ganttString(r) == "P1[0-3] P2[3-6] IDLE[6-9] P3[9-11] P4[11-15] P5[15-17] P6[17-19]",
              "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 32.0 / 6, "retorno promedio 5,33");
        checkNear(averageWaiting(r), 16.0 / 6, "espera promedio 2,67");
        checkEq(r.idleTime, 3, "CPU ociosa");
        checkNear(cpuUsage(r), 1600.0 / 19, "uso de CPU 84,21 %");
    });

    runTest("conjunto3.txt con SJF (valores calculados a mano)", [] {
        const std::vector<Process> list = loadOk("conjunto3.txt");
        if (list.empty()) return;
        SJFScheduler sjf;
        const ScheduleResult r = sjf.run(list);
        // t=0: P1 y P2 empatan (ráfaga 3, misma llegada) -> P1 por orden del archivo.
        // t=11: P5 y P6 empatan (ráfaga 2) -> P5 por llegar antes.
        check(ganttString(r) == "P1[0-3] P2[3-6] IDLE[6-9] P3[9-11] P5[11-13] P6[13-15] P4[15-19]",
              "Gantt: " + ganttString(r));
        checkNear(averageTurnaround(r), 28.0 / 6, "retorno promedio 4,67");
        checkNear(averageWaiting(r), 12.0 / 6, "espera promedio 2,00");
        checkNear(cpuUsage(r), 1600.0 / 19, "uso de CPU 84,21 %");
    });

    runTest("ejemplo_con_errores.txt: 3 válidos y 7 errores con su línea", [] {
        const LoadResult r = FileHandler::loadProcesses(dataFile("ejemplo_con_errores.txt"));
        check(r.fileError.empty(), "el archivo se abre");
        check(listString(r.processes) == "P1(0,5,1) P4(3,2,0) P7(6,2,3)",
              "válidos: " + listString(r.processes));
        checkEq(static_cast<long long>(r.errors.size()), 7, "cantidad de errores");
        std::set<int> lines;
        for (const LineError& e : r.errors) lines.insert(e.lineNumber);
        check(lines == std::set<int>({8, 9, 11, 12, 13, 15, 16}), "números de línea de los errores");
        check(!r.ok() && r.hasProcesses(), "no está ok, pero hay procesos para simular");
    });

    // =========================================================================
    //  Formatos aceptados
    // =========================================================================
    runTest("Separadores: espacios, tabuladores, comas y punto y coma", [] {
        const LoadResult r = parseText("A 0 3 1\nB\t1\t2\t0\nC,2,4,2\nD; 3; 1; 1\nE , 4 , 2 , 3\n");
        check(r.ok(), "sin errores: " + r.errorReport());
        check(listString(r.processes) == "A(0,3,1) B(1,2,0) C(2,4,2) D(3,1,1) E(4,2,3)",
              "contenido: " + listString(r.processes));
    });

    runTest("Comentarios, líneas vacías, CRLF y BOM de UTF-8", [] {
        const LoadResult r = parseText("\xEF\xBB\xBFP1 0 5 2\r\n\r\n# comentario\r\n   \r\n  # otro\r\nP2 1 3 1\r\n");
        check(r.ok(), "sin errores: " + r.errorReport());
        check(listString(r.processes) == "P1(0,5,2) P2(1,3,1)", "contenido: " + listString(r.processes));
    });

    runTest("Fila de títulos sin '#' y prioridad omitida", [] {
        const LoadResult r = parseText("ID Llegada Rafaga Prioridad\nP1 0 4\nP2 2 3 5\n");
        check(r.ok(), "sin errores: " + r.errorReport());
        check(listString(r.processes) == "P1(0,4,0) P2(2,3,5)", "contenido: " + listString(r.processes));
        // Un proceso que se llama "ID" sigue siendo válido si sus datos son números.
        const LoadResult s = parseText("ID 0 4 1\n");
        check(listString(s.processes) == "ID(0,4,1)", "proceso con ID \"ID\"");
    });

    // =========================================================================
    //  Entradas inválidas: se informan y no detienen el programa
    // =========================================================================
    runTest("Datos no numéricos, decimales y desbordes", [] {
        check(contains(firstError(parseText("P1 x 3 1")), "no es un número entero"), "llegada con letras");
        check(contains(firstError(parseText("P1 0 2.5 1")), "sin decimales"), "ráfaga decimal");
        check(contains(firstError(parseText("P1 0 3 99999999999")), "demasiado grande"), "prioridad desbordada");
        check(contains(firstError(parseText("P1 0 3 +1")), "no es un número entero"), "signo +");
        check(contains(firstError(parseText("P1 0 3abc 1")), "no es un número entero"), "número con basura");
    });

    runTest("Valores fuera de rango (regla de Process::validate)", [] {
        check(contains(firstError(parseText("P1 -1 3 1")), "negativo"), "llegada negativa");
        check(contains(firstError(parseText("P1 0 0 1")), "mayor que 0"), "ráfaga cero");
        check(contains(firstError(parseText("P1 0 -4 1")), "mayor que 0"), "ráfaga negativa");
        check(contains(firstError(parseText("P1 0 3 -2")), "prioridad negativa"), "prioridad negativa");
    });

    runTest("Cantidad de campos incorrecta y campos vacíos", [] {
        check(contains(firstError(parseText("P1 0")), "Faltan datos"), "faltan campos");
        check(contains(firstError(parseText("P1")), "Faltan datos"), "solo el ID");
        check(contains(firstError(parseText("P1 0 3 1 7")), "Sobran datos"), "sobra un campo");
        check(contains(firstError(parseText("P1,,3,1")), "campo vacío"), "doble coma");
        check(contains(firstError(parseText("P1,0,3,")), "campo vacío"), "coma al final");
    });

    runTest("ID repetido: se conserva el primero", [] {
        const LoadResult r = parseText("P1 0 3 1\nP2 1 2 1\nP1 5 5 5\n");
        check(listString(r.processes) == "P1(0,3,1) P2(1,2,1)", "se conserva el primero");
        checkEq(static_cast<long long>(r.errors.size()), 1, "un error");
        if (!r.errors.empty()) {
            checkEq(r.errors[0].lineNumber, 3, "línea del error");
            check(contains(r.errors[0].message, "ya apareció"), "mensaje de ID repetido");
            check(contains(r.errors[0].toString(), "Línea 3:"), "texto para mostrar");
        }
    });

    runTest("Archivo inexistente, vacío o solo con comentarios", [] {
        const LoadResult missing = FileHandler::loadProcesses(dataFile("no_existe_12345.txt"));
        check(contains(missing.fileError, "No se pudo abrir"), "archivo inexistente");
        check(!missing.ok() && !missing.hasProcesses(), "sin procesos");
        const LoadResult empty = parseText("");
        check(contains(empty.fileError, "no contiene procesos"), "archivo vacío");
        const LoadResult comments = parseText("# solo\n# comentarios\n\n");
        check(contains(comments.fileError, "no contiene procesos"), "solo comentarios");
        const LoadResult allBad = parseText("x\ny\n");
        check(allBad.fileError.empty() && allBad.errors.size() == 2 && !allBad.hasProcesses(),
              "todas las líneas con error");
    });

    runTest("Línea suelta con parseLine", [] {
        std::optional<Process> p;
        check(FileHandler::parseLine("  P9 4 6 2  ", p).empty() && p.has_value(), "línea válida");
        check(p && p->id() == "P9" && p->burstTime() == 6, "datos de la línea");
        check(FileHandler::parseLine("# nada", p).empty() && !p.has_value(), "comentario");
        check(!FileHandler::parseLine("P9 4", p).empty() && !p.has_value(), "línea con error");
    });

    // =========================================================================
    //  Guardar y volver a leer
    // =========================================================================
    runTest("Guardar una lista y volver a leerla da la misma lista", [] {
        const std::vector<Process> list = {Process("P1", 0, 8, 3), Process("Larguisimo_10", 12, 1, 0),
                                           Process("X", 3, 250, 7)};
        std::stringstream buffer;
        FileHandler::writeProcesses(buffer, list);
        const LoadResult r = FileHandler::parseProcesses(buffer);
        check(r.ok(), "relectura sin errores: " + r.errorReport());
        check(listString(r.processes) == listString(list), "misma lista: " + listString(r.processes));

        const std::string path = dataFile("_prueba_guardado.tmp");
        check(FileHandler::saveProcesses(path, list).empty(), "se guarda en disco");
        const LoadResult fromDisk = FileHandler::loadProcesses(path);
        check(listString(fromDisk.processes) == listString(list), "misma lista desde el disco");
        std::remove(path.c_str());

        check(!FileHandler::saveProcesses(path, {}).empty(), "lista vacía no se guarda");
        check(!FileHandler::saveProcesses(g_dataDir + "/no_existe/x/y.txt", list).empty(),
              "carpeta inexistente");
        check(contains(FileHandler::formatHelp(), "ID  llegada  ráfaga"), "ayuda del formato");
    });

    // =========================================================================
    //  Creación manual de procesos
    // =========================================================================
    runTest("Agregar, editar y quitar procesos a mano", [] {
        std::vector<Process> list;
        check(ProcessGenerator::addProcess(list, "P1", 0, 5, 2).empty(), "agregar P1");
        check(ProcessGenerator::addProcess(list, "P2", 1, 3).empty(), "agregar P2 sin prioridad");
        check(contains(ProcessGenerator::addProcess(list, "P1", 4, 4, 1), "Ya existe"), "ID repetido");
        check(contains(ProcessGenerator::addProcess(list, "P 3", 4, 4, 1), "espacios"), "ID con espacio");
        check(contains(ProcessGenerator::addProcess(list, "P3", 4, 0, 1), "mayor que 0"), "ráfaga cero");
        check(listString(list) == "P1(0,5,2) P2(1,3,0)", "lista: " + listString(list));

        check(ProcessGenerator::editProcess(list, "P1", "P1", 2, 6, 1).empty(), "editar P1");
        check(ProcessGenerator::editProcess(list, "P2", "Q2", 1, 3, 4).empty(), "renombrar P2 a Q2");
        check(contains(ProcessGenerator::editProcess(list, "Q2", "P1", 1, 3, 4), "otro proceso"),
              "renombrar a un ID ocupado");
        check(contains(ProcessGenerator::editProcess(list, "P9", "P9", 1, 3, 4), "No existe"),
              "editar inexistente");
        check(contains(ProcessGenerator::editProcess(list, "P1", "P1", -1, 3, 4), "negativo"),
              "editar con dato inválido");
        check(listString(list) == "P1(2,6,1) Q2(1,3,4)", "lista editada: " + listString(list));

        check(ProcessGenerator::removeProcess(list, "P1").empty(), "quitar P1");
        check(contains(ProcessGenerator::removeProcess(list, "P1"), "No existe"), "quitar dos veces");
        check(listString(list) == "Q2(1,3,4)", "lista final: " + listString(list));
    });

    runTest("Sugerir el siguiente ID libre", [] {
        check(ProcessGenerator::suggestId({}) == "P1", "lista vacía");
        check(ProcessGenerator::suggestId({Process("P1", 0, 1), Process("P7", 0, 1), Process("Px", 0, 1)}) == "P8",
              "después de P7");
        check(ProcessGenerator::suggestId({Process("A2", 0, 1)}, "A") == "A3", "otro prefijo");
    });

    // =========================================================================
    //  Generación aleatoria
    // =========================================================================
    runTest("Generación aleatoria: cantidad, rangos, IDs y orden por llegada", [] {
        ProcessGenerator gen(12345u);
        GeneratorConfig cfg;
        cfg.count = 50;
        cfg.minArrival = 3;
        cfg.maxArrival = 20;
        cfg.minBurst = 2;
        cfg.maxBurst = 9;
        cfg.minPriority = 1;
        cfg.maxPriority = 4;
        cfg.firstAtZero = false;
        std::vector<Process> list;
        check(gen.generate(cfg, list).empty(), "genera sin error");
        checkEq(static_cast<long long>(list.size()), 50, "cantidad");
        bool inRange = true;
        bool sorted = true;
        bool idsOk = true;
        for (std::size_t i = 0; i < list.size(); ++i) {
            const Process& p = list[i];
            inRange = inRange && p.arrivalTime() >= 3 && p.arrivalTime() <= 20 && p.burstTime() >= 2 &&
                      p.burstTime() <= 9 && p.priority() >= 1 && p.priority() <= 4;
            if (i > 0) sorted = sorted && list[i - 1].arrivalTime() <= p.arrivalTime();
            idsOk = idsOk && p.id() == "P" + std::to_string(i + 1);
        }
        check(inRange, "todos los valores dentro de los rangos");
        check(sorted, "ordenados por llegada");
        check(idsOk, "IDs P1..P50 en orden");
        FCFSScheduler fcfs;
        const ScheduleResult r = fcfs.run(list);
        checkEq(static_cast<long long>(r.processes.size()), 50, "la lista generada se puede simular");
    });

    runTest("Generación aleatoria: misma semilla, misma lista; primero en t=0", [] {
        GeneratorConfig cfg;  // valores por omisión: 5 procesos, primero en t = 0
        std::vector<Process> a;
        std::vector<Process> b;
        ProcessGenerator g1(777u);
        ProcessGenerator g2(777u);
        check(g1.generate(cfg, a).empty() && g2.generate(cfg, b).empty(), "generan sin error");
        check(listString(a) == listString(b), "misma semilla: " + listString(a));
        checkEq(g1.seed(), 777, "semilla guardada");
        check(!a.empty() && a.front().arrivalTime() == 0, "el primero llega en t = 0");

        ProcessGenerator random;  // semilla de std::random_device
        std::vector<Process> c;
        check(random.generate(cfg, c).empty() && c.size() == 5, "semilla aleatoria");
    });

    runTest("Generación aleatoria: parámetros inválidos no cambian la lista", [] {
        ProcessGenerator gen(1u);
        std::vector<Process> list = {Process("Z", 0, 1)};
        GeneratorConfig cfg;
        cfg.count = 0;
        check(contains(gen.generate(cfg, list), "cantidad"), "cantidad 0");
        cfg = GeneratorConfig{};
        cfg.count = GeneratorConfig::kMaxCount + 1;
        check(contains(gen.generate(cfg, list), "cantidad"), "cantidad excesiva");
        cfg = GeneratorConfig{};
        cfg.minBurst = 0;
        check(contains(gen.generate(cfg, list), "ráfaga"), "ráfaga mínima 0");
        cfg = GeneratorConfig{};
        cfg.minArrival = 8;
        cfg.maxArrival = 2;
        check(contains(gen.generate(cfg, list), "mayor que el máximo"), "mínimo > máximo");
        cfg = GeneratorConfig{};
        cfg.maxPriority = GeneratorConfig::kMaxValue + 1;
        check(contains(gen.generate(cfg, list), "no puede pasar"), "máximo excesivo");
        cfg = GeneratorConfig{};
        cfg.idPrefix = "P ";
        check(contains(gen.generate(cfg, list), "prefijo"), "prefijo con espacio");
        check(listString(list) == "Z(0,1,0)", "la lista no cambió");
    });

    // =========================================================================
    //  Exportación de resultados (.txt y .csv)
    // =========================================================================
    // FCFS y SJF sobre el Conjunto 1: 15,25 / 8,75 y 14,25 / 7,75 (calculados
    // a mano en la bitácora); gana SJF por menor espera promedio.
    const auto conjunto1Results = [] {
        const std::vector<Process> list = loadOk("conjunto1.txt");
        FCFSScheduler fcfs;
        SJFScheduler sjf;
        return std::vector<SystemMetrics>{computeMetrics(fcfs.run(list)), computeMetrics(sjf.run(list))};
    };

    runTest("Exportar informe .txt: procesos, métricas y conclusión", [&] {
        const std::vector<SystemMetrics> results = conjunto1Results();
        std::ostringstream out;
        ResultExporter::writeText(out, results, "Conjunto 1");
        const std::string text = out.str();
        check(contains(text, "Resultados de la simulación: Conjunto 1"), "título");
        check(contains(text, "Algoritmos: FCFS, SJF"), "lista de algoritmos");
        check(contains(text, "Retorno promedio    : 15,25"), "retorno FCFS 15,25");
        check(contains(text, "Espera promedio     : 8,75"), "espera FCFS 8,75");
        check(contains(text, "Retorno promedio    : 14,25"), "retorno SJF 14,25");
        check(contains(text, "Espera promedio     : 7,75"), "espera SJF 7,75");
        check(contains(text, "Comparación (de mejor a peor)"), "tabla comparativa");
        check(contains(text, "Conclusión: " + chooseBestAlgorithm(results).conclusion),
              "misma conclusión que chooseBestAlgorithm");
        check(text.find("\nSJF ") < text.find("\nFCFS ", text.find("Comparación")),
              "SJF primero en la comparación");
        for (const ProcessMetrics& p : results[0].processes) {
            check(contains(text, "\n" + p.processId + " "), "fila del proceso " + p.processId);
        }
        // Columnas alineadas aunque "Ráfaga" tenga acento: la fila de títulos
        // y la del primer proceso miden lo mismo en caracteres.
        std::istringstream lines(text);
        std::string line, header;
        while (std::getline(lines, line) && header.empty()) {
            if (line.rfind("Proceso", 0) == 0) header = line;
        }
        std::getline(lines, line);
        std::size_t headerChars = 0, rowChars = 0;
        for (unsigned char c : header) headerChars += (c & 0xC0) != 0x80;
        for (unsigned char c : line) rowChars += (c & 0xC0) != 0x80;
        checkEq(static_cast<long long>(rowChars), static_cast<long long>(headerChars),
                "columnas alineadas con acentos");

        std::ostringstream single;
        ResultExporter::writeText(single, {results[0]});
        check(!contains(single.str(), "Comparación"), "un solo algoritmo: sin comparación");
        check(contains(single.str(), "Resultados de la simulación\n"), "sin título opcional");
    });

    runTest("Exportar .csv para Excel: BOM, punto y coma, coma decimal", [&] {
        const std::vector<SystemMetrics> results = conjunto1Results();
        std::ostringstream out;
        ResultExporter::writeCsv(out, results);
        const std::string csv = out.str();
        check(csv.rfind("\xEF\xBB\xBF" "Algoritmo;Proceso;Llegada;Ráfaga;", 0) == 0, "BOM y títulos");
        std::istringstream lines(csv.substr(3));
        std::string line;
        std::vector<std::string> all;
        while (std::getline(lines, line)) {
            check(!line.empty() && line.back() == '\r', "línea con CRLF");
            if (!line.empty() && line.back() == '\r') line.pop_back();
            all.push_back(line);
        }
        const std::size_t perAlgorithm = results[0].processes.size();
        // títulos + 2 x procesos + línea vacía + títulos del resumen + 2 filas
        checkEq(static_cast<long long>(all.size()), static_cast<long long>(1 + 2 * perAlgorithm + 1 + 1 + 2),
                "cantidad de líneas");
        check(all[1 + 2 * perAlgorithm].empty(), "línea vacía entre los dos bloques");
        const std::string& p1 = results[0].processes[0].processId;
        check(all[1].rfind("FCFS;" + p1 + ";", 0) == 0, "primera fila de procesos");
        check(all[all.size() - 2].rfind("FCFS;15,25;8,75;", 0) == 0, "resumen FCFS: " + all[all.size() - 2]);
        check(all.back().rfind("SJF;14,25;7,75;", 0) == 0, "resumen SJF: " + all.back());
        check(all[all.size() - 2].substr(all[all.size() - 2].rfind(';')) == ";2", "FCFS en posición 2");
        check(all.back().substr(all.back().rfind(';')) == ";1", "SJF en posición 1");

        // Nombres con separador o comillas van entre comillas (RFC 4180).
        std::vector<SystemMetrics> odd = {results[0]};
        odd[0].algorithm = "RR; \"q\"=4";
        std::ostringstream oddOut;
        ResultExporter::writeCsv(oddOut, odd);
        check(contains(oddOut.str(), "\"RR; \"\"q\"\"=4\";"), "campo con ; y comillas escapado");
    });

    runTest("Guardar resultados en disco: .txt, .csv y errores", [&] {
        const std::vector<SystemMetrics> results = conjunto1Results();
        const auto readAll = [](const std::string& path) {
            std::ifstream in(path, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        };
        const std::string txt = dataFile("_prueba_resultados.TXT");
        check(ResultExporter::save(txt, results, "Conjunto 1").empty(), "se guarda el .TXT (mayúsculas)");
        std::ostringstream expectedTxt;
        ResultExporter::writeText(expectedTxt, results, "Conjunto 1");
        check(readAll(txt) == expectedTxt.str(), "el archivo .txt tiene el informe");
        std::remove(txt.c_str());

        const std::string csv = dataFile("_prueba_resultados.csv");
        check(ResultExporter::save(csv, results).empty(), "se guarda el .csv");
        std::ostringstream expectedCsv;
        ResultExporter::writeCsv(expectedCsv, results);
        check(readAll(csv) == expectedCsv.str(), "el archivo .csv tiene la tabla");
        std::remove(csv.c_str());

        check(contains(ResultExporter::save(csv, {}), "No hay resultados"), "sin resultados");
        check(contains(ResultExporter::save(dataFile("_x.xlsx"), results), ".txt"), "extensión no admitida");
        check(contains(ResultExporter::save(dataFile("sin_extension"), results), ".csv"), "sin extensión");
        check(contains(ResultExporter::save(g_dataDir + "/no_existe/x/r.txt", results), "No se pudo crear"),
              "carpeta inexistente");
    });

    std::cout << "\n" << (g_checks - g_failures) << " de " << g_checks << " comprobaciones correctas.\n";
    if (g_failures == 0) {
        std::cout << "Todas las pruebas pasaron.\n";
        return 0;
    }
    std::cout << g_failures << " comprobaciones fallaron.\n";
    return 1;
}
