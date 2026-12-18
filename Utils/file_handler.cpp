// =============================================================================
//  Archivo     : Utils/file_handler.cpp
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//
//  Descripción :
//    Implementación de la lectura y escritura de archivos de procesos.
//    Cada línea se divide en campos, cada número se convierte con
//    std::from_chars (sin excepciones y detectando desbordes) y los datos se
//    validan con Process::validate, la misma regla que usa el motor. Así un
//    error se informa con su número de línea y el programa sigue funcionando.
// =============================================================================
#include "Utils/file_handler.h"

#include <cctype>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <istream>
#include <ostream>
#include <set>
#include <sstream>
#include <system_error>

namespace {

// Nombres de los campos, en el orden del archivo (para los mensajes).
const char* const kFieldNames[] = {"ID", "llegada", "ráfaga", "prioridad"};

bool isBlank(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

std::string trim(const std::string& s) {
    std::size_t first = 0;
    std::size_t last = s.size();
    while (first < last && isBlank(s[first])) ++first;
    while (last > first && isBlank(s[last - 1])) --last;
    return s.substr(first, last - first);
}

// Quita la marca de orden de bytes (BOM) que agrega el Bloc de notas de
// Windows al guardar en UTF-8; si no se quita, el primer ID quedaría con
// caracteres invisibles.
void stripBom(std::string& line) {
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

// Divide la línea en campos. Las comas y los punto y coma separan campos de
// forma estricta (",," es un campo vacío y se informa como error); dentro de
// cada trozo, los espacios y tabuladores también separan campos.
// Devuelve "" o el mensaje de error.
std::string splitFields(const std::string& line, std::vector<std::string>& fields) {
    fields.clear();
    const bool hasStrictSeparators = line.find_first_of(",;") != std::string::npos;

    std::vector<std::string> chunks;
    if (hasStrictSeparators) {
        std::string current;
        for (char c : line) {
            if (c == ',' || c == ';') {
                chunks.push_back(current);
                current.clear();
            } else {
                current += c;
            }
        }
        chunks.push_back(current);
    } else {
        chunks.push_back(line);
    }

    for (const std::string& chunk : chunks) {
        std::istringstream words(chunk);
        std::string word;
        bool any = false;
        while (words >> word) {
            fields.push_back(word);
            any = true;
        }
        if (!any) {
            return "Hay un campo vacío entre separadores (por ejemplo \",,\" o una coma al final).";
        }
    }
    return "";
}

// Convierte 'text' en entero. Devuelve "" o el mensaje de error.
std::string parseInt(const std::string& text, const char* fieldName, int& value) {
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);

    if (ec == std::errc::result_out_of_range) {
        return std::string("El valor de ") + fieldName + " (" + text +
               ") es demasiado grande.";
    }
    if (ec != std::errc() || ptr != end) {
        if (text.find('.') != std::string::npos) {
            return std::string("El valor de ") + fieldName + " (" + text +
                   ") debe ser un número entero, sin decimales.";
        }
        return std::string("El valor de ") + fieldName + " (" + text +
               ") no es un número entero.";
    }
    return "";
}

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

// Una fila de títulos sin '#' ("ID Llegada Ráfaga Prioridad") se acepta solo
// como primera línea de datos: se reconoce porque empieza con "ID" y su
// segundo campo no es un número.
bool looksLikeHeader(const std::vector<std::string>& fields) {
    if (fields.size() < 2 || !equalsIgnoreCase(fields[0], "ID")) return false;
    int dummy = 0;
    return !parseInt(fields[1], "llegada", dummy).empty();
}

}  // namespace

// -----------------------------------------------------------------------------
//  LineError y LoadResult
// -----------------------------------------------------------------------------
std::string LineError::toString() const {
    return "Línea " + std::to_string(lineNumber) + ": " + message + "  ->  \"" + text + "\"";
}

std::string LoadResult::errorReport() const {
    std::string report;
    if (!fileError.empty()) {
        report += fileError + "\n";
    }
    for (const LineError& e : errors) {
        report += e.toString() + "\n";
    }
    return report;
}

// -----------------------------------------------------------------------------
//  Lectura
// -----------------------------------------------------------------------------
namespace FileHandler {

std::string parseLine(const std::string& rawLine, std::optional<Process>& out) {
    out.reset();
    const std::string line = trim(rawLine);
    if (line.empty() || line[0] == '#') {
        return "";  // línea vacía o comentario
    }

    std::vector<std::string> fields;
    const std::string splitError = splitFields(line, fields);
    if (!splitError.empty()) {
        return splitError;
    }
    if (fields.size() < 3) {
        return "Faltan datos: se esperaban ID, llegada, ráfaga y prioridad (opcional), "
               "pero la línea tiene " + std::to_string(fields.size()) + " campo(s).";
    }
    if (fields.size() > 4) {
        return "Sobran datos: se esperaban como máximo 4 campos (ID, llegada, ráfaga y "
               "prioridad), pero la línea tiene " + std::to_string(fields.size()) + ".";
    }

    int values[3] = {0, 0, 0};  // llegada, ráfaga, prioridad (0 si se omite)
    for (std::size_t i = 1; i < fields.size(); ++i) {
        const std::string error = parseInt(fields[i], kFieldNames[i], values[i - 1]);
        if (!error.empty()) {
            return error;
        }
    }

    // Misma regla que el constructor de Process, pero sin excepciones.
    const std::string error = Process::validate(fields[0], values[0], values[1], values[2]);
    if (!error.empty()) {
        return error;
    }
    out.emplace(fields[0], values[0], values[1], values[2]);
    return "";
}

LoadResult parseProcesses(std::istream& in) {
    LoadResult result;
    std::set<std::string> seenIds;
    std::string rawLine;
    int lineNumber = 0;
    bool firstDataLine = true;

    while (std::getline(in, rawLine)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripBom(rawLine);
        }
        if (!rawLine.empty() && rawLine.back() == '\r') {
            rawLine.pop_back();  // archivos con saltos de línea de Windows (CRLF)
        }

        const std::string line = trim(rawLine);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (firstDataLine) {
            firstDataLine = false;
            std::vector<std::string> fields;
            if (splitFields(line, fields).empty() && looksLikeHeader(fields)) {
                continue;  // fila de títulos sin '#'
            }
        }

        std::optional<Process> process;
        const std::string error = parseLine(line, process);
        if (!error.empty()) {
            result.errors.push_back({lineNumber, line, error});
            continue;
        }
        if (!seenIds.insert(process->id()).second) {
            result.errors.push_back(
                {lineNumber, line,
                 "El ID \"" + process->id() + "\" ya apareció en una línea anterior; "
                 "cada proceso necesita un ID único."});
            continue;
        }
        result.processes.push_back(*process);
    }

    if (result.processes.empty() && result.errors.empty()) {
        result.fileError = "El archivo no contiene procesos (solo líneas vacías o comentarios).";
    }
    return result;
}

LoadResult loadProcesses(const std::string& path) {
    std::ifstream file(path, std::ios::binary);  // binario: los CRLF se quitan a mano
    if (!file) {
        LoadResult result;
        result.fileError = "No se pudo abrir el archivo \"" + path +
                           "\". Verifique la ruta y que el archivo exista.";
        return result;
    }
    return parseProcesses(file);
}

// -----------------------------------------------------------------------------
//  Escritura
// -----------------------------------------------------------------------------
void writeProcesses(std::ostream& out, const std::vector<Process>& processes) {
    out << "# Lista de procesos - Simulador de Planificación de CPU (Equipo 6)\n"
        << "# Formato: ID  llegada  ráfaga  prioridad\n"
        << "# " << std::left << std::setw(8) << "ID" << std::setw(9) << "Llegada"
        << std::setw(8) << "Ráfaga" << "Prioridad\n";
    for (const Process& p : processes) {
        out << "  " << std::left << std::setw(8) << p.id() << ' ' << std::setw(8)
            << p.arrivalTime() << ' ' << std::setw(7) << p.burstTime() << ' '
            << p.priority() << '\n';
    }
}

std::string saveProcesses(const std::string& path, const std::vector<Process>& processes) {
    if (processes.empty()) {
        return "No hay procesos para guardar.";
    }
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return "No se pudo crear el archivo \"" + path +
               "\". Verifique la ruta y los permisos de la carpeta.";
    }
    writeProcesses(file, processes);
    file.flush();
    if (!file) {
        return "Ocurrió un error al escribir el archivo \"" + path + "\".";
    }
    return "";
}

std::string formatHelp() {
    return "Formato del archivo de procesos:\n"
           "  - Un proceso por línea:  ID  llegada  ráfaga  [prioridad]\n"
           "  - Separe los datos con espacios, tabuladores, comas o punto y coma.\n"
           "  - Llegada >= 0, ráfaga > 0 y prioridad >= 0, todos enteros.\n"
           "  - La prioridad es opcional (vale 0 si se omite).\n"
           "  - El ID es único y no lleva espacios, comas ni punto y coma.\n"
           "  - Las líneas que empiezan con # son comentarios.\n"
           "  Ejemplo:  P1  0  8  3\n";
}

}  // namespace FileHandler
