// Archivo: UI/results_display.cpp
// Proyecto: Simulador de Planificación de CPU (Equipo 6 - SO UCAB)
// Autor: Franco Luca Medina
// Implementación de tablas, diagrama de Gantt, barras comparativas y colores.

#include "UI/results_display.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

namespace ResultsDisplay {
namespace {

bool gColorsEnabled = true;

constexpr const char* kReset         = "\033[0m";
constexpr const char* kBold          = "\033[1m";
constexpr const char* kDim           = "\033[2m";
constexpr const char* kGreen         = "\033[32m";
constexpr const char* kYellow        = "\033[33m";
constexpr const char* kMagenta       = "\033[35m";
constexpr const char* kCyan          = "\033[36m";
constexpr const char* kBrightRed     = "\033[91m";
constexpr const char* kBrightGreen   = "\033[92m";
constexpr const char* kBrightYellow  = "\033[93m";
constexpr const char* kBrightBlue    = "\033[94m";
constexpr const char* kBrightMagenta = "\033[95m";
constexpr const char* kBrightCyan    = "\033[96m";

const std::vector<const char*>& processPalette() {
    static const std::vector<const char*> kPalette = {
        kBrightCyan, kBrightGreen, kBrightYellow, kBrightMagenta, kBrightBlue,
        kCyan, kGreen, kYellow, kMagenta, kBrightRed
    };
    return kPalette;
}

std::string style(const std::string& text, const char* ansiCode) {
    if (!gColorsEnabled || ansiCode == nullptr || ansiCode[0] == '\0') {
        return text;
    }
    return std::string(ansiCode) + text + kReset;
}

std::string repeatStr(const std::string& unit, std::size_t count) {
    std::string out;
    out.reserve(unit.size() * count);
    for (std::size_t i = 0; i < count; ++i) {
        out += unit;
    }
    return out;
}

// Arma las líneas horizontales de las tablas según el ancho de cada columna.
std::string buildRule(const std::vector<std::size_t>& colWidths,
                      const std::string& left,
                      const std::string& mid,
                      const std::string& right,
                      const std::string& fill = "─") {
    std::string line = left;
    for (std::size_t i = 0; i < colWidths.size(); ++i) {
        line += repeatStr(fill, colWidths[i] + 2);
        line += (i + 1 < colWidths.size()) ? mid : right;
    }
    return line;
}

// Corta un párrafo en líneas que quepan dentro del recuadro de conclusión.
std::vector<std::string> wrapText(const std::string& text, std::size_t maxWidth) {
    std::vector<std::string> lines;
    std::istringstream paragraphs(text);
    std::string paragraph;

    while (std::getline(paragraphs, paragraph)) {
        if (paragraph.empty()) {
            lines.emplace_back("");
            continue;
        }
        std::istringstream words(paragraph);
        std::string word;
        std::string current;

        while (words >> word) {
            if (current.empty()) {
                current = word;
            } else if (visualWidth(current) + 1 + visualWidth(word) <= maxWidth) {
                current += ' ';
                current += word;
            } else {
                lines.push_back(current);
                current = word;
            }
        }
        if (!current.empty()) {
            lines.push_back(current);
        }
    }
    if (lines.empty()) {
        lines.emplace_back("");
    }
    return lines;
}

bool isWinner(const AlgorithmComparison& comparison, const std::string& name) {
    return std::find(comparison.winners.begin(),
                     comparison.winners.end(),
                     name) != comparison.winners.end();
}

struct BarItem {
    std::string label;
    double value = 0.0;
    std::string formattedValue;
    bool highlight = false;
};

// Dibuja un gráfico de barras horizontales escalado al valor máximo del grupo.
void printBarChart(const std::string& title,
                   const std::string& subtitle,
                   const std::vector<BarItem>& items) {
    if (items.empty()) {
        return;
    }

    std::size_t maxLabel = 10;
    double maxValue = 0.0;
    double minValue = items.front().value;
    for (const auto& item : items) {
        maxLabel = std::max(maxLabel, visualWidth(item.label));
        maxValue = std::max(maxValue, item.value);
        minValue = std::min(minValue, item.value);
    }

    constexpr std::size_t kMaxBarWidth = 34;

    std::cout << "\n  " << style(title, kBold);
    if (!subtitle.empty()) {
        std::cout << " " << style("(" + subtitle + ")", kDim);
    }
    std::cout << "\n  " << style(repeatStr("─", maxLabel + kMaxBarWidth + 16), kDim) << "\n";

    for (const auto& item : items) {
        std::size_t barLen = 0;
        if (maxValue > 0.0) {
            const double ratio = item.value / maxValue;
            barLen = static_cast<std::size_t>(
                std::lround(ratio * static_cast<double>(kMaxBarWidth)));
            if (item.value > 0.0 && barLen == 0) {
                barLen = 1;
            }
        }

        const bool isBestBar = std::fabs(item.value - minValue) < 1e-9;
        const char* barColor = kBrightCyan;
        if (item.highlight) {
            barColor = kBrightGreen;
        } else if (isBestBar) {
            barColor = kGreen;
        } else if (maxValue > 0.0 && item.value >= maxValue * 0.999) {
            barColor = kBrightYellow;
        }

        std::cout << "  "
                  << style(padRight(item.label, maxLabel), item.highlight ? kBold : "")
                  << " │ "
                  << style(repeatStr("█", barLen), barColor)
                  << style(repeatStr("░", kMaxBarWidth - barLen), kDim)
                  << " "
                  << style(item.formattedValue, item.highlight ? kBrightGreen : kBold);
        if (item.highlight) {
            std::cout << style(" ★", kBrightGreen);
        }
        std::cout << "\n";
    }
}

}  // namespace

void initConsole() {
#ifdef _WIN32
    // Activa UTF-8 y secuencias ANSI en la consola de Windows.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE && hOut != nullptr) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            if (!SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                gColorsEnabled = false;
            }
        } else {
            gColorsEnabled = false;
        }
    } else {
        gColorsEnabled = false;
    }
#else
    gColorsEnabled = true;
#endif
}

void setColorsEnabled(bool enabled) noexcept {
    gColorsEnabled = enabled;
}

bool colorsEnabled() noexcept {
    return gColorsEnabled;
}

void clearScreen() {
    if (gColorsEnabled) {
        std::cout << "\033[2J\033[H" << std::flush;
    } else {
        std::cout << "\n" << repeatStr("=", 78) << "\n\n";
    }
}

// Cuenta caracteres UTF-8 reales (salta bytes de continuación 10xxxxxx) para
// que std::string::size() no descuadre las columnas con tildes.
std::size_t visualWidth(const std::string& utf8) {
    std::size_t count = 0;
    for (unsigned char c : utf8) {
        if ((c & 0xC0u) != 0x80u) {
            ++count;
        }
    }
    return count;
}

std::string padRight(const std::string& utf8, std::size_t width) {
    const std::size_t w = visualWidth(utf8);
    return (w >= width) ? utf8 : utf8 + std::string(width - w, ' ');
}

std::string padLeft(const std::string& utf8, std::size_t width) {
    const std::size_t w = visualWidth(utf8);
    return (w >= width) ? utf8 : std::string(width - w, ' ') + utf8;
}

std::string centerText(const std::string& utf8, std::size_t width) {
    const std::size_t w = visualWidth(utf8);
    if (w >= width) {
        return utf8;
    }
    const std::size_t leftPad = (width - w) / 2;
    const std::size_t rightPad = (width - w) - leftPad;
    return std::string(leftPad, ' ') + utf8 + std::string(rightPad, ' ');
}

void printBanner(const std::string& title, const std::string& subtitle) {
    constexpr std::size_t kInnerWidth = 74;
    std::cout << style("╔" + repeatStr("═", kInnerWidth) + "╗", kBrightCyan) << "\n";
    std::cout << style("║", kBrightCyan)
              << style(centerText(title, kInnerWidth), kBold)
              << style("║", kBrightCyan) << "\n";
    if (!subtitle.empty()) {
        std::cout << style("║", kBrightCyan)
                  << style(centerText(subtitle, kInnerWidth), kCyan)
                  << style("║", kBrightCyan) << "\n";
    }
    std::cout << style("╚" + repeatStr("═", kInnerWidth) + "╝", kBrightCyan) << "\n";
}

void printSectionTitle(const std::string& title) {
    const std::size_t lineLen = std::max<std::size_t>(40, visualWidth(title) + 4);
    std::cout << "\n" << style("▸ " + title, kBrightCyan) << "\n"
              << style(repeatStr("─", lineLen), kDim) << "\n";
}

void printSuccess(const std::string& message) {
    std::cout << style("[OK] ", kBrightGreen) << message << "\n";
}

void printWarning(const std::string& message) {
    std::cout << style("[AVISO] ", kBrightYellow) << message << "\n";
}

void printError(const std::string& message) {
    std::cout << style("[ERROR] ", kBrightRed) << message << "\n";
}

void printInfo(const std::string& message) {
    std::cout << style("[INFO] ", kBrightCyan) << message << "\n";
}

void showProcessList(const std::vector<Process>& processes,
                     const std::string& sourceLabel) {
    std::string header = "Procesos cargados (" + std::to_string(processes.size()) + ")";
    if (!sourceLabel.empty()) {
        header += " — " + sourceLabel;
    }
    printSectionTitle(header);

    if (processes.empty()) {
        printWarning("No hay procesos cargados actualmente.");
        return;
    }

    std::vector<std::size_t> w = {4, 8, 7, 7, 9};
    for (std::size_t i = 0; i < processes.size(); ++i) {
        w[0] = std::max(w[0], std::to_string(i + 1).size());
        w[1] = std::max(w[1], visualWidth(processes[i].id()));
        w[2] = std::max(w[2], std::to_string(processes[i].arrivalTime()).size());
        w[3] = std::max(w[3], std::to_string(processes[i].burstTime()).size());
        w[4] = std::max(w[4], std::to_string(processes[i].priority()).size());
    }

    std::cout << style(buildRule(w, "┌", "┬", "┐"), kDim) << "\n";
    std::cout << style("│ ", kDim) << style(padLeft("#", w[0]), kBold)
              << style(" │ ", kDim) << style(padRight("ID", w[1]), kBold)
              << style(" │ ", kDim) << style(padLeft("Llegada", w[2]), kBold)
              << style(" │ ", kDim) << style(padLeft("Ráfaga", w[3]), kBold)
              << style(" │ ", kDim) << style(padLeft("Prioridad", w[4]), kBold)
              << style(" │", kDim) << "\n";
    std::cout << style(buildRule(w, "├", "┼", "┤"), kDim) << "\n";

    int totalBurst = 0;
    for (std::size_t i = 0; i < processes.size(); ++i) {
        const Process& p = processes[i];
        totalBurst += p.burstTime();
        std::cout << style("│ ", kDim) << padLeft(std::to_string(i + 1), w[0])
                  << style(" │ ", kDim) << style(padRight(p.id(), w[1]), kBrightCyan)
                  << style(" │ ", kDim) << padLeft(std::to_string(p.arrivalTime()), w[2])
                  << style(" │ ", kDim) << padLeft(std::to_string(p.burstTime()), w[3])
                  << style(" │ ", kDim) << padLeft(std::to_string(p.priority()), w[4])
                  << style(" │", kDim) << "\n";
    }

    std::cout << style(buildRule(w, "└", "┴", "┘"), kDim) << "\n";
    std::cout << style("  Suma total de ráfagas: " + std::to_string(totalBurst) +
                           " u.t.  |  Prioridad: número menor = mayor prioridad.\n",
                       kDim);
}

// Dibuja el diagrama de Gantt por filas (máx. 82 columnas) para que no se
// rompa en terminales chicas si hay muchos tramos (ej. Round Robin q=2).
void showGanttChart(const ScheduleResult& result) {
    printSectionTitle("Diagrama de Gantt — " + result.algorithm);

    if (result.gantt.empty()) {
        printWarning("No hay tramos para mostrar en el diagrama de Gantt.");
        return;
    }

    const auto& palette = processPalette();
    std::map<std::string, const char*> colorMap;
    std::size_t nextColor = 0;
    for (const auto& p : result.processes) {
        colorMap[p.id()] = palette[nextColor % palette.size()];
        ++nextColor;
    }

    // Ancho de cada bloque: lo que necesite el nombre o el número del eje, o
    // 2 columnas por unidad de tiempo (tope 16), con un mínimo de 4.
    std::vector<std::size_t> boxWidths;
    boxWidths.reserve(result.gantt.size());
    for (const auto& slice : result.gantt) {
        const std::string label = slice.isIdle() ? "IDLE" : slice.processId;
        const std::size_t minForLabel = visualWidth(label) + 2;
        const std::size_t minForTime = std::to_string(slice.end).size() + 2;
        const std::size_t scaled =
            static_cast<std::size_t>(std::min(slice.duration() * 2, 16));
        boxWidths.push_back(std::max({minForLabel, minForTime, scaled, std::size_t{4}}));
    }

    // Reparte los bloques en filas de hasta 82 columnas; cada fila se dibuja
    // con borde superior, nombres, borde inferior y eje de tiempos.
    constexpr std::size_t kMaxRowWidth = 82;
    std::size_t idx = 0;
    while (idx < result.gantt.size()) {
        const std::size_t startIdx = idx;
        std::size_t rowWidth = 1;

        while (idx < result.gantt.size()) {
            const std::size_t needed = boxWidths[idx] + 1;
            if (idx > startIdx && rowWidth + needed > kMaxRowWidth) {
                break;
            }
            rowWidth += needed;
            ++idx;
        }

        std::string topLine = "  ┌";
        std::string botLine = "  └";
        std::ostringstream midLine;
        midLine << "  " << style("│", kDim);

        for (std::size_t i = startIdx; i < idx; ++i) {
            const auto& slice = result.gantt[i];
            topLine += repeatStr("─", boxWidths[i]) + ((i + 1 < idx) ? "┬" : "┐");
            botLine += repeatStr("─", boxWidths[i]) + ((i + 1 < idx) ? "┴" : "┘");

            if (slice.isIdle()) {
                midLine << style(centerText("IDLE", boxWidths[i]), kDim);
            } else {
                const auto it = colorMap.find(slice.processId);
                const char* col = (it != colorMap.end()) ? it->second : kBrightCyan;
                midLine << style(centerText(slice.processId, boxWidths[i]), col);
            }
            midLine << style("│", kDim);
        }

        // Eje inferior de tiempos alineado con los bordes verticales de cada bloque.
        std::string timeLine = "  ";
        const std::string firstT = std::to_string(result.gantt[startIdx].start);
        timeLine += firstT;
        std::size_t cursor = firstT.size();
        std::size_t boundary = 0;

        for (std::size_t i = startIdx; i < idx; ++i) {
            boundary += boxWidths[i] + 1;
            const std::string endT = std::to_string(result.gantt[i].end);
            if (boundary > cursor) {
                timeLine += std::string(boundary - cursor, ' ');
                cursor = boundary;
            } else {
                timeLine += ' ';
                ++cursor;
            }
            timeLine += endT;
            cursor += endT.size();
        }

        std::cout << style(topLine, kDim) << "\n"
                  << midLine.str() << "\n"
                  << style(botLine, kDim) << "\n"
                  << style(timeLine, kBold) << "\n\n";
    }

    std::cout << style("  Secuencia: ", kDim);
    for (std::size_t i = 0; i < result.gantt.size(); ++i) {
        const auto& s = result.gantt[i];
        const std::string token =
            s.processId + "[" + std::to_string(s.start) + "-" + std::to_string(s.end) + "]";
        if (s.isIdle()) {
            std::cout << style(token, kDim);
        } else {
            const auto it = colorMap.find(s.processId);
            std::cout << style(token, (it != colorMap.end()) ? it->second : kBrightCyan);
        }
        if (i + 1 < result.gantt.size()) {
            std::cout << style(" -> ", kDim);
        }
    }
    std::cout << "\n";
}

void showProcessMetricsTable(const SystemMetrics& metrics) {
    printSectionTitle("Métricas por proceso — " + metrics.algorithm);

    std::vector<std::size_t> w = {4, 7, 6, 4, 6, 5, 7, 6, 9};
    for (const auto& pm : metrics.processes) {
        w[0] = std::max(w[0], visualWidth(pm.processId));
        w[1] = std::max(w[1], std::to_string(pm.arrivalTime).size());
        w[2] = std::max(w[2], std::to_string(pm.burstTime).size());
        w[3] = std::max(w[3], std::to_string(pm.priority).size());
        w[4] = std::max(w[4], std::to_string(pm.startTime).size());
        w[5] = std::max(w[5], std::to_string(pm.finishTime).size());
        w[6] = std::max(w[6], std::to_string(pm.turnaroundTime).size());
        w[7] = std::max(w[7], std::to_string(pm.waitingTime).size());
        w[8] = std::max(w[8], std::to_string(pm.responseTime).size());
    }

    const std::string avgRet = formatDecimal(metrics.avgTurnaroundTime);
    const std::string avgEsp = formatDecimal(metrics.avgWaitingTime);
    const std::string avgRes = formatDecimal(metrics.avgResponseTime);
    w[0] = std::max(w[0], visualWidth("Prom."));
    w[6] = std::max(w[6], visualWidth(avgRet));
    w[7] = std::max(w[7], visualWidth(avgEsp));
    w[8] = std::max(w[8], visualWidth(avgRes));

    std::cout << style(buildRule(w, "┌", "┬", "┐"), kDim) << "\n";
    std::cout << style("│ ", kDim) << style(padRight("ID", w[0]), kBold)
              << style(" │ ", kDim) << style(padLeft("Llegada", w[1]), kBold)
              << style(" │ ", kDim) << style(padLeft("Ráfaga", w[2]), kBold)
              << style(" │ ", kDim) << style(padLeft("Prio", w[3]), kBold)
              << style(" │ ", kDim) << style(padLeft("Inicio", w[4]), kBold)
              << style(" │ ", kDim) << style(padLeft("Fin", w[5]), kBold)
              << style(" │ ", kDim) << style(padLeft("Retorno", w[6]), kBold)
              << style(" │ ", kDim) << style(padLeft("Espera", w[7]), kBold)
              << style(" │ ", kDim) << style(padLeft("Respuesta", w[8]), kBold)
              << style(" │", kDim) << "\n";
    std::cout << style(buildRule(w, "├", "┼", "┤"), kDim) << "\n";

    for (const auto& pm : metrics.processes) {
        std::cout << style("│ ", kDim) << style(padRight(pm.processId, w[0]), kBrightCyan)
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.arrivalTime), w[1])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.burstTime), w[2])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.priority), w[3])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.startTime), w[4])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.finishTime), w[5])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.turnaroundTime), w[6])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.waitingTime), w[7])
                  << style(" │ ", kDim) << padLeft(std::to_string(pm.responseTime), w[8])
                  << style(" │", kDim) << "\n";
    }

    std::cout << style(buildRule(w, "├", "┼", "┤"), kDim) << "\n";
    std::cout << style("│ ", kDim) << style(padRight("Prom.", w[0]), kBrightGreen)
              << style(" │ ", kDim) << padLeft("—", w[1])
              << style(" │ ", kDim) << padLeft("—", w[2])
              << style(" │ ", kDim) << padLeft("—", w[3])
              << style(" │ ", kDim) << padLeft("—", w[4])
              << style(" │ ", kDim) << padLeft("—", w[5])
              << style(" │ ", kDim) << style(padLeft(avgRet, w[6]), kBrightGreen)
              << style(" │ ", kDim) << style(padLeft(avgEsp, w[7]), kBrightGreen)
              << style(" │ ", kDim) << style(padLeft(avgRes, w[8]), kBrightGreen)
              << style(" │", kDim) << "\n";
    std::cout << style(buildRule(w, "└", "┴", "┘"), kDim) << "\n";
}

void showSystemMetricsSummary(const SystemMetrics& metrics) {
    printSectionTitle("Métricas del sistema — " + metrics.algorithm);

    const std::vector<std::pair<std::string, std::string>> rows = {
        {"Tiempo de retorno promedio",   formatDecimal(metrics.avgTurnaroundTime) + " u.t."},
        {"Tiempo de espera promedio",    formatDecimal(metrics.avgWaitingTime) + " u.t."},
        {"Tiempo de respuesta promedio", formatDecimal(metrics.avgResponseTime) + " u.t."},
        {"Uso de CPU",                   formatPercent(metrics.cpuUtilization)},
        {"Tiempo total / ocupado / ocioso",
         std::to_string(metrics.totalTime) + " / " + std::to_string(metrics.busyTime) +
             " / " + std::to_string(metrics.idleTime) + " u.t."},
        {"Cambios de contexto",          std::to_string(metrics.contextSwitches)},
        {"Rendimiento (throughput)",     formatDecimal(metrics.throughput) + " proc./u.t."}
    };

    std::vector<std::size_t> w = {32, 22};
    for (const auto& row : rows) {
        w[0] = std::max(w[0], visualWidth(row.first));
        w[1] = std::max(w[1], visualWidth(row.second));
    }

    std::cout << style(buildRule(w, "┌", "┬", "┐"), kDim) << "\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const char* valColor = (i < 4) ? kBrightYellow : kBrightCyan;
        std::cout << style("│ ", kDim) << padRight(rows[i].first, w[0])
                  << style(" │ ", kDim) << style(padLeft(rows[i].second, w[1]), valColor)
                  << style(" │", kDim) << "\n";
    }
    std::cout << style(buildRule(w, "└", "┴", "┘"), kDim) << "\n";
}

void showStateTrace(const ScheduleResult& result) {
    printSectionTitle("Traza de estados — " + result.algorithm);

    if (result.events.empty()) {
        printWarning("No se registraron transiciones de estado.");
        return;
    }

    std::vector<std::size_t> w = {8, 7, 26};
    for (const auto& ev : result.events) {
        const std::string transition = toString(ev.from) + " -> " + toString(ev.to);
        w[0] = std::max(w[0], std::to_string(ev.time).size() + 4);
        w[1] = std::max(w[1], visualWidth(ev.processId));
        w[2] = std::max(w[2], visualWidth(transition));
    }

    std::cout << style(buildRule(w, "┌", "┬", "┐"), kDim) << "\n";
    std::cout << style("│ ", kDim) << style(padLeft("Instante", w[0]), kBold)
              << style(" │ ", kDim) << style(padRight("Proceso", w[1]), kBold)
              << style(" │ ", kDim) << style(padRight("Transición", w[2]), kBold)
              << style(" │", kDim) << "\n";
    std::cout << style(buildRule(w, "├", "┼", "┤"), kDim) << "\n";

    for (const auto& ev : result.events) {
        const std::string timeStr = "t = " + std::to_string(ev.time);
        const std::string transition = toString(ev.from) + " -> " + toString(ev.to);
        const char* trColor = kCyan;
        if (ev.to == ProcessState::Running) {
            trColor = kBrightGreen;
        } else if (ev.to == ProcessState::Terminated) {
            trColor = kBrightYellow;
        } else if (ev.from == ProcessState::Running && ev.to == ProcessState::Ready) {
            trColor = kBrightMagenta;
        }

        std::cout << style("│ ", kDim) << padLeft(timeStr, w[0])
                  << style(" │ ", kDim) << style(padRight(ev.processId, w[1]), kBrightCyan)
                  << style(" │ ", kDim) << style(padRight(transition, w[2]), trColor)
                  << style(" │", kDim) << "\n";
    }
    std::cout << style(buildRule(w, "└", "┴", "┘"), kDim) << "\n";
}

void showSingleSimulation(const ScheduleResult& result,
                          const SystemMetrics& metrics,
                          bool includeTrace) {
    showGanttChart(result);
    showProcessMetricsTable(metrics);
    showSystemMetricsSummary(metrics);
    if (includeTrace) {
        showStateTrace(result);
    }
}

void showComparison(const AlgorithmComparison& comparison) {
    printSectionTitle("Tabla comparativa de algoritmos (ordenados de mejor a peor)");

    if (comparison.ranking.empty()) {
        printWarning("No hay resultados para comparar.");
        return;
    }

    std::vector<std::size_t> w = {4, 12, 13, 12, 15, 9, 11};
    for (std::size_t i = 0; i < comparison.ranking.size(); ++i) {
        const auto& m = comparison.ranking[i];
        w[0] = std::max(w[0], std::to_string(i + 1).size() + 2);
        w[1] = std::max(w[1], visualWidth(m.algorithm));
        w[2] = std::max(w[2], visualWidth(formatDecimal(m.avgTurnaroundTime)));
        w[3] = std::max(w[3], visualWidth(formatDecimal(m.avgWaitingTime)));
        w[4] = std::max(w[4], visualWidth(formatDecimal(m.avgResponseTime)));
        w[5] = std::max(w[5], visualWidth(formatPercent(m.cpuUtilization)));
        w[6] = std::max(w[6], std::to_string(m.contextSwitches).size());
    }

    std::cout << style(buildRule(w, "┌", "┬", "┐"), kDim) << "\n";
    std::cout << style("│ ", kDim) << style(padLeft("Pos.", w[0]), kBold)
              << style(" │ ", kDim) << style(padRight("Algoritmo", w[1]), kBold)
              << style(" │ ", kDim) << style(padLeft("Retorno prom.", w[2]), kBold)
              << style(" │ ", kDim) << style(padLeft("Espera prom.", w[3]), kBold)
              << style(" │ ", kDim) << style(padLeft("Respuesta prom.", w[4]), kBold)
              << style(" │ ", kDim) << style(padLeft("Uso CPU", w[5]), kBold)
              << style(" │ ", kDim) << style(padLeft("Cambios ctx", w[6]), kBold)
              << style(" │", kDim) << "\n";
    std::cout << style(buildRule(w, "├", "┼", "┤"), kDim) << "\n";

    for (std::size_t i = 0; i < comparison.ranking.size(); ++i) {
        const auto& m = comparison.ranking[i];
        const bool winner = isWinner(comparison, m.algorithm);
        const std::string posStr = winner ? "★ 1" : std::to_string(i + 1);
        const char* rowColor = winner ? kBrightGreen : "";

        std::cout << style("│ ", kDim) << style(padLeft(posStr, w[0]), rowColor)
                  << style(" │ ", kDim) << style(padRight(m.algorithm, w[1]), winner ? kBrightGreen : kBrightCyan)
                  << style(" │ ", kDim) << style(padLeft(formatDecimal(m.avgTurnaroundTime), w[2]), rowColor)
                  << style(" │ ", kDim) << style(padLeft(formatDecimal(m.avgWaitingTime), w[3]), winner ? kBrightGreen : kBold)
                  << style(" │ ", kDim) << style(padLeft(formatDecimal(m.avgResponseTime), w[4]), rowColor)
                  << style(" │ ", kDim) << style(padLeft(formatPercent(m.cpuUtilization), w[5]), rowColor)
                  << style(" │ ", kDim) << style(padLeft(std::to_string(m.contextSwitches), w[6]), rowColor)
                  << style(" │", kDim) << "\n";
    }
    std::cout << style(buildRule(w, "└", "┴", "┘"), kDim) << "\n";

    printSectionTitle("Gráficos comparativos en consola");

    std::vector<BarItem> waitBars;
    std::vector<BarItem> turnaroundBars;
    std::vector<BarItem> responseBars;
    std::vector<BarItem> switchBars;

    for (const auto& m : comparison.ranking) {
        const bool winner = isWinner(comparison, m.algorithm);
        waitBars.push_back({m.algorithm, m.avgWaitingTime,
                            formatDecimal(m.avgWaitingTime), winner});
        turnaroundBars.push_back({m.algorithm, m.avgTurnaroundTime,
                                  formatDecimal(m.avgTurnaroundTime), winner});
        responseBars.push_back({m.algorithm, m.avgResponseTime,
                                formatDecimal(m.avgResponseTime), winner});
        switchBars.push_back({m.algorithm, static_cast<double>(m.contextSwitches),
                              std::to_string(m.contextSwitches), winner});
    }

    printBarChart("Tiempo de espera promedio", "menor es mejor", waitBars);
    printBarChart("Tiempo de retorno promedio", "menor es mejor", turnaroundBars);
    printBarChart("Tiempo de respuesta promedio", "menor es mejor", responseBars);
    printBarChart("Cambios de contexto", "menor sobrecarga", switchBars);

    printSectionTitle("Conclusión automática");
    constexpr std::size_t kBoxWidth = 74;
    std::cout << style("╔" + repeatStr("═", kBoxWidth) + "╗", kBrightGreen) << "\n";
    std::cout << style("║ ", kBrightGreen)
              << style(padRight("Criterio decisivo: " + comparison.decidedBy, kBoxWidth - 2), kBold)
              << style(" ║", kBrightGreen) << "\n";
    std::cout << style("╠" + repeatStr("─", kBoxWidth) + "╣", kBrightGreen) << "\n";

    for (const auto& line : wrapText(comparison.conclusion, kBoxWidth - 2)) {
        std::cout << style("║ ", kBrightGreen)
                  << padRight(line, kBoxWidth - 2)
                  << style(" ║", kBrightGreen) << "\n";
    }
    std::cout << style("╚" + repeatStr("═", kBoxWidth) + "╝", kBrightGreen) << "\n";
}

}  // namespace ResultsDisplay