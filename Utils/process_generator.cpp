// =============================================================================
//  Archivo     : Utils/process_generator.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//
//  Descripción :
//    Implementación de la creación manual y aleatoria de procesos.
//    La generación aleatoria usa std::mt19937 (Mersenne Twister) con
//    distribuciones uniformes enteras de <random>; la semilla se guarda para
//    poder repetir exactamente la misma lista.
// =============================================================================
#include "Utils/process_generator.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {

// Datos de un proceso antes de crear el objeto (para poder ordenarlos).
struct Draft {
    int arrival;
    int burst;
    int priority;
};

// Posición del proceso con ID 'id' en la lista, o -1 si no está.
int indexOf(const std::vector<Process>& list, const std::string& id) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id() == id) return static_cast<int>(i);
    }
    return -1;
}

std::string checkRange(const char* name, int minValue, int maxValue, int lowest) {
    if (minValue < lowest) {
        return std::string("El mínimo de ") + name + " debe ser " + std::to_string(lowest) +
               " o mayor.";
    }
    if (maxValue > GeneratorConfig::kMaxValue) {
        return std::string("El máximo de ") + name + " no puede pasar de " +
               std::to_string(GeneratorConfig::kMaxValue) + ".";
    }
    if (minValue > maxValue) {
        return std::string("El mínimo de ") + name + " (" + std::to_string(minValue) +
               ") es mayor que el máximo (" + std::to_string(maxValue) + ").";
    }
    return "";
}

}  // namespace

// -----------------------------------------------------------------------------
//  Construcción
// -----------------------------------------------------------------------------
ProcessGenerator::ProcessGenerator() : ProcessGenerator(std::random_device{}()) {}

ProcessGenerator::ProcessGenerator(std::uint32_t seed) : seed_(seed), engine_(seed) {}

// -----------------------------------------------------------------------------
//  Generación aleatoria
// -----------------------------------------------------------------------------
std::string ProcessGenerator::validateConfig(const GeneratorConfig& config) {
    if (config.count < 1 || config.count > GeneratorConfig::kMaxCount) {
        return "La cantidad de procesos debe estar entre 1 y " +
               std::to_string(GeneratorConfig::kMaxCount) + ".";
    }
    std::string error = checkRange("llegada", config.minArrival, config.maxArrival, 0);
    if (error.empty()) error = checkRange("ráfaga", config.minBurst, config.maxBurst, 1);
    if (error.empty()) error = checkRange("prioridad", config.minPriority, config.maxPriority, 0);
    if (!error.empty()) return error;

    // El prefijo más un número debe formar un ID válido para Process.
    const std::string sampleId = config.idPrefix + std::to_string(config.count);
    if (config.idPrefix.empty() ||
        !Process::validate(sampleId, 0, 1, 0).empty()) {
        return "El prefijo de los ID no puede estar vacío ni tener espacios, comas ni "
               "punto y coma.";
    }
    return "";
}

std::string ProcessGenerator::generate(const GeneratorConfig& config,
                                       std::vector<Process>& out) {
    const std::string error = validateConfig(config);
    if (!error.empty()) return error;

    std::uniform_int_distribution<int> arrival(config.minArrival, config.maxArrival);
    std::uniform_int_distribution<int> burst(config.minBurst, config.maxBurst);
    std::uniform_int_distribution<int> priority(config.minPriority, config.maxPriority);

    std::vector<Draft> drafts;
    drafts.reserve(static_cast<std::size_t>(config.count));
    for (int i = 0; i < config.count; ++i) {
        // Se sortean en este orden fijo para que una semilla dé siempre lo mismo.
        const int a = arrival(engine_);
        const int b = burst(engine_);
        const int p = priority(engine_);
        drafts.push_back({a, b, p});
    }

    // Ordena por llegada (estable: los empates conservan el orden del sorteo)
    // para que P1 sea el primero en llegar y la tabla se lea de arriba abajo.
    std::stable_sort(drafts.begin(), drafts.end(),
                     [](const Draft& x, const Draft& y) { return x.arrival < y.arrival; });
    if (config.firstAtZero) {
        drafts.front().arrival = 0;  // evita que la CPU arranque ociosa
    }

    std::vector<Process> result;
    result.reserve(drafts.size());
    for (std::size_t i = 0; i < drafts.size(); ++i) {
        result.emplace_back(config.idPrefix + std::to_string(i + 1), drafts[i].arrival,
                            drafts[i].burst, drafts[i].priority);
    }
    out = std::move(result);
    return "";
}

// -----------------------------------------------------------------------------
//  Creación manual
// -----------------------------------------------------------------------------
std::string ProcessGenerator::addProcess(std::vector<Process>& list, const std::string& id,
                                         int arrivalTime, int burstTime, int priority) {
    const std::string error = Process::validate(id, arrivalTime, burstTime, priority);
    if (!error.empty()) return error;
    if (indexOf(list, id) >= 0) {
        return "Ya existe un proceso con el ID \"" + id + "\". Use otro ID.";
    }
    list.emplace_back(id, arrivalTime, burstTime, priority);
    return "";
}

std::string ProcessGenerator::editProcess(std::vector<Process>& list, const std::string& id,
                                          const std::string& newId, int arrivalTime,
                                          int burstTime, int priority) {
    const int index = indexOf(list, id);
    if (index < 0) {
        return "No existe un proceso con el ID \"" + id + "\".";
    }
    const std::string error = Process::validate(newId, arrivalTime, burstTime, priority);
    if (!error.empty()) return error;
    const int other = indexOf(list, newId);
    if (other >= 0 && other != index) {
        return "Ya existe otro proceso con el ID \"" + newId + "\". Use otro ID.";
    }
    list[static_cast<std::size_t>(index)] = Process(newId, arrivalTime, burstTime, priority);
    return "";
}

std::string ProcessGenerator::removeProcess(std::vector<Process>& list, const std::string& id) {
    const int index = indexOf(list, id);
    if (index < 0) {
        return "No existe un proceso con el ID \"" + id + "\".";
    }
    list.erase(list.begin() + index);
    return "";
}

std::string ProcessGenerator::suggestId(const std::vector<Process>& list,
                                        const std::string& prefix) {
    // Busca el mayor número usado con ese prefijo (P1, P7, P12 -> 12) y suma 1.
    int highest = 0;
    for (const Process& p : list) {
        const std::string& id = p.id();
        if (id.size() <= prefix.size() || id.compare(0, prefix.size(), prefix) != 0) continue;
        const std::string digits = id.substr(prefix.size());
        if (digits.size() > 6 ||
            !std::all_of(digits.begin(), digits.end(),
                         [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; })) {
            continue;
        }
        highest = std::max(highest, std::stoi(digits));
    }
    return prefix + std::to_string(highest + 1);
}
