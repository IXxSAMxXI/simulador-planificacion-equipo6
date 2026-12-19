// =============================================================================
//  Archivo     : Utils/result_exporter.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//
//  Implementación de la exportación de resultados (ver result_exporter.h).
// =============================================================================
#include "Utils/result_exporter.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <ostream>

namespace {

using Row = std::vector<std::string>;

// Largo de un texto UTF-8 en caracteres (no en bytes), para alinear columnas
// con acentos: "Ráfaga" ocupa 6 columnas aunque tenga 7 bytes.
std::size_t displayWidth(const std::string& text) {
    std::size_t width = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {  // los bytes 10xxxxxx continúan un carácter
            ++width;
        }
    }
    return width;
}

// Escribe una tabla con columnas alineadas: la primera a la izquierda (son
// nombres) y las demás a la derecha (son números). Complejidad O(celdas).
void writeTable(std::ostream& out, const std::vector<Row>& rows) {
    std::vector<std::size_t> widths;
    for (const Row& row : rows) {
        widths.resize(std::max(widths.size(), row.size()), 0);
        for (std::size_t c = 0; c < row.size(); ++c) {
            widths[c] = std::max(widths[c], displayWidth(row[c]));
        }
    }
    for (const Row& row : rows) {
        std::string line;
        for (std::size_t c = 0; c < row.size(); ++c) {
            const std::string padding(widths[c] - displayWidth(row[c]), ' ');
            if (c > 0) line += "  ";
            line += (c == 0) ? row[c] + padding : padding + row[c];
        }
        // Sin espacios al final de la línea.
        line.erase(line.find_last_not_of(' ') + 1);
        out << line << "\n";
    }
}

void writeBanner(std::ostream& out, const std::string& text) {
    const std::string rule(60, '=');
    out << rule << "\n " << text << "\n" << rule << "\n";
}

std::string toText(int value) {
    return std::to_string(value);
}

// Campo CSV: se encierra entre comillas si trae el separador, comillas o un
// salto de línea, y las comillas internas se duplican (regla de RFC 4180).
std::string csvField(const std::string& text) {
    if (text.find_first_of(";\"\r\n") == std::string::npos) {
        return text;
    }
    std::string quoted = "\"";
    for (char c : text) {
        if (c == '"') quoted += '"';
        quoted += c;
    }
    return quoted + "\"";
}

void writeCsvRow(std::ostream& out, const Row& row) {
    for (std::size_t c = 0; c < row.size(); ++c) {
        if (c > 0) out << ';';
        out << csvField(row[c]);
    }
    out << "\r\n";  // Excel espera CRLF
}

// Posición de cada resultado (en el orden de 'results') según el criterio de
// chooseBestAlgorithm. Los que empatan en el primer lugar comparten el 1.
std::vector<int> positions(const std::vector<SystemMetrics>& results,
                           const AlgorithmComparison& comparison) {
    std::vector<int> pos(results.size(), 0);
    std::vector<bool> taken(comparison.ranking.size(), false);
    for (std::size_t i = 0; i < results.size(); ++i) {
        for (std::size_t r = 0; r < comparison.ranking.size(); ++r) {
            const SystemMetrics& m = comparison.ranking[r];
            // Se busca por nombre y valores, por si dos resultados se llaman igual.
            if (!taken[r] && m.algorithm == results[i].algorithm &&
                m.avgWaitingTime == results[i].avgWaitingTime &&
                m.avgTurnaroundTime == results[i].avgTurnaroundTime) {
                taken[r] = true;
                const bool winner = std::find(comparison.winners.begin(), comparison.winners.end(),
                                              m.algorithm) != comparison.winners.end();
                pos[i] = winner ? 1 : static_cast<int>(r) + 1;
                break;
            }
        }
    }
    return pos;
}

std::string lowerExtension(const std::string& path) {
    const std::size_t dot = path.find_last_of('.');
    const std::size_t slash = path.find_last_of("/\\");
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) {
        return "";
    }
    std::string ext = path.substr(dot);
    for (char& c : ext) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return ext;
}

}  // namespace

namespace ResultExporter {

void writeText(std::ostream& out, const std::vector<SystemMetrics>& results,
               const std::string& title) {
    out << "Simulador de Algoritmos de Planificación de CPU - Equipo 6\n";
    out << "Resultados de la simulación" << (title.empty() ? "" : ": " + title) << "\n";
    std::string names;
    for (const SystemMetrics& m : results) {
        names += (names.empty() ? "" : ", ") + m.algorithm;
    }
    out << "Algoritmos: " << names << "\n";
    out << "Retorno = fin - llegada; espera = retorno - ráfaga; respuesta = inicio - llegada.\n";

    // Un bloque por algoritmo: tabla de procesos y métricas del sistema.
    for (const SystemMetrics& m : results) {
        out << "\n";
        writeBanner(out, m.algorithm);
        std::vector<Row> rows = {
            {"Proceso", "Llegada", "Ráfaga", "Prioridad", "Inicio", "Fin", "Retorno", "Espera", "Respuesta"}};
        for (const ProcessMetrics& p : m.processes) {
            rows.push_back({p.processId, toText(p.arrivalTime), toText(p.burstTime),
                            toText(p.priority), toText(p.startTime), toText(p.finishTime),
                            toText(p.turnaroundTime), toText(p.waitingTime), toText(p.responseTime)});
        }
        writeTable(out, rows);
        out << "\n";
        out << "Retorno promedio    : " << formatDecimal(m.avgTurnaroundTime) << "\n";
        out << "Espera promedio     : " << formatDecimal(m.avgWaitingTime) << "\n";
        out << "Respuesta promedio  : " << formatDecimal(m.avgResponseTime) << "\n";
        out << "Uso de CPU          : " << formatPercent(m.cpuUtilization) << "  (ocupada "
            << m.busyTime << ", ociosa " << m.idleTime << ", total " << m.totalTime << ")\n";
        out << "Cambios de contexto : " << m.contextSwitches << "\n";
        out << "Rendimiento         : " << formatDecimal(m.throughput)
            << " procesos por unidad de tiempo\n";
    }

    // Con dos o más algoritmos: tabla comparativa ordenada y conclusión.
    if (results.size() >= 2) {
        const AlgorithmComparison comparison = chooseBestAlgorithm(results);
        out << "\n";
        writeBanner(out, "Comparación (de mejor a peor)");
        std::vector<Row> rows = {
            {"Algoritmo", "Espera", "Retorno", "Respuesta", "Uso de CPU", "Cambios"}};
        for (const SystemMetrics& m : comparison.ranking) {
            rows.push_back({m.algorithm, formatDecimal(m.avgWaitingTime),
                            formatDecimal(m.avgTurnaroundTime), formatDecimal(m.avgResponseTime),
                            formatPercent(m.cpuUtilization), toText(m.contextSwitches)});
        }
        writeTable(out, rows);
        out << "\nConclusión: " << comparison.conclusion << "\n";
    }
}

void writeCsv(std::ostream& out, const std::vector<SystemMetrics>& results) {
    out << "\xEF\xBB\xBF";  // BOM UTF-8: Excel muestra bien "Ráfaga" y los acentos

    // Bloque 1: una fila por proceso y algoritmo.
    writeCsvRow(out, {"Algoritmo", "Proceso", "Llegada", "Ráfaga", "Prioridad", "Inicio", "Fin",
                      "Retorno", "Espera", "Respuesta"});
    for (const SystemMetrics& m : results) {
        for (const ProcessMetrics& p : m.processes) {
            writeCsvRow(out, {m.algorithm, p.processId, toText(p.arrivalTime), toText(p.burstTime),
                              toText(p.priority), toText(p.startTime), toText(p.finishTime),
                              toText(p.turnaroundTime), toText(p.waitingTime),
                              toText(p.responseTime)});
        }
    }

    // Bloque 2: resumen por algoritmo, en el orden en que se simularon.
    out << "\r\n";
    writeCsvRow(out, {"Algoritmo", "Retorno promedio", "Espera promedio", "Respuesta promedio",
                      "Uso de CPU (%)", "Tiempo total", "CPU ocupada", "CPU ociosa",
                      "Cambios de contexto", "Rendimiento", "Posición"});
    if (results.empty()) {
        return;
    }
    const std::vector<int> pos = positions(results, chooseBestAlgorithm(results));
    for (std::size_t i = 0; i < results.size(); ++i) {
        const SystemMetrics& m = results[i];
        writeCsvRow(out, {m.algorithm, formatDecimal(m.avgTurnaroundTime),
                          formatDecimal(m.avgWaitingTime), formatDecimal(m.avgResponseTime),
                          formatDecimal(m.cpuUtilization), toText(m.totalTime), toText(m.busyTime),
                          toText(m.idleTime), toText(m.contextSwitches),
                          formatDecimal(m.throughput), toText(pos[i])});
    }
}

std::string save(const std::string& path, const std::vector<SystemMetrics>& results,
                 const std::string& title) {
    if (results.empty()) {
        return "No hay resultados para exportar. Ejecute primero una simulación.";
    }
    const std::string ext = lowerExtension(path);
    if (ext != ".txt" && ext != ".csv") {
        return "El archivo \"" + path + "\" debe terminar en .txt (informe) o .csv (Excel).";
    }
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return "No se pudo crear el archivo \"" + path +
               "\". Verifique la ruta y los permisos de la carpeta.";
    }
    if (ext == ".csv") {
        writeCsv(file, results);
    } else {
        writeText(file, results, title);
    }
    file.flush();
    if (!file) {
        return "Ocurrió un error al escribir el archivo \"" + path + "\".";
    }
    return "";
}

}  // namespace ResultExporter
