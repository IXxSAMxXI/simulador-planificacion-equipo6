// =============================================================================
//  Archivo     : Utils/file_handler.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Lectura y escritura de listas de procesos en archivos de texto
//    (conjunto1.txt, conjunto2.txt, conjunto3.txt o los del usuario).
//
//    Formato (detalle en docs/formato_archivos.md):
//      - Un proceso por línea:  ID  llegada  ráfaga  [prioridad]
//      - Separadores: espacios, tabuladores, comas o punto y coma.
//      - La prioridad es opcional (vale 0 si se omite).
//      - Las líneas vacías y las que empiezan con '#' se ignoran.
//
//    Política ante errores (criterio de la Fase 2: un archivo inválido no
//    detiene el programa): ninguna función lanza excepciones por culpa del
//    contenido del archivo. Las líneas válidas se cargan y cada línea con
//    error se informa con su número y el motivo, para que la interfaz decida
//    si usa los procesos válidos o pide corregir el archivo.
// =============================================================================
#pragma once

#include "Core/process.h"

#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

// -----------------------------------------------------------------------------
//  Error de una línea del archivo.
// -----------------------------------------------------------------------------
struct LineError {
    int lineNumber = 0;   // número de línea en el archivo, contando desde 1
    std::string text;     // contenido de la línea, sin el salto de línea
    std::string message;  // motivo del error, en español

    // Texto listo para mostrar: "Línea 4: <motivo>  ->  <contenido>".
    std::string toString() const;
};

// -----------------------------------------------------------------------------
//  Resultado de leer un archivo de procesos.
// -----------------------------------------------------------------------------
struct LoadResult {
    std::vector<Process> processes;  // procesos válidos, en el orden del archivo
    std::vector<LineError> errors;   // una entrada por cada línea con error
    std::string fileError;           // error que impidió leer el archivo ("" si no hubo)

    // true si el archivo se leyó sin ningún error y trajo al menos un proceso.
    bool ok() const noexcept {
        return fileError.empty() && errors.empty() && !processes.empty();
    }
    // true si hay procesos válidos que se pueden simular (aunque haya errores).
    bool hasProcesses() const noexcept { return !processes.empty(); }

    // Resumen de varias líneas con todos los errores (vacío si no hay).
    std::string errorReport() const;
};

namespace FileHandler {

// Lee los procesos del archivo 'path'. Nunca lanza excepciones por el
// contenido: si el archivo no se puede abrir, lo informa en fileError.
LoadResult loadProcesses(const std::string& path);

// Igual que loadProcesses, pero lee de un flujo ya abierto. La usan las
// pruebas automáticas y sirve para leer texto pegado por el usuario.
LoadResult parseProcesses(std::istream& in);

// Revisa una sola línea. Devuelve "" si no tiene errores o el mensaje del
// error. Si la línea traía un proceso válido, lo deja en 'out'; si era una
// línea vacía o un comentario, 'out' queda vacío y también devuelve "".
std::string parseLine(const std::string& line, std::optional<Process>& out);

// Guarda la lista en 'path' con el mismo formato que se lee (incluye una
// cabecera de comentarios). Devuelve "" si se guardó o el mensaje de error.
std::string saveProcesses(const std::string& path, const std::vector<Process>& processes);

// Escribe la lista en un flujo con el formato del archivo.
void writeProcesses(std::ostream& out, const std::vector<Process>& processes);

// Texto corto que explica el formato, para mostrarlo en la interfaz.
std::string formatHelp();

}  // namespace FileHandler
