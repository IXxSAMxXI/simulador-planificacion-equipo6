// =============================================================================
//  Archivo     : Utils/result_exporter.h
//  Proyecto    : Simulador de Algoritmos de Planificación de CPU
//  Asignatura  : Sistemas Operativos - UCAB - Prof. Gustavo Lara Jr.
//  Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6
//  Estándar    : ISO C++17
//
//  Descripción :
//    Exporta los resultados de una o varias simulaciones (las SystemMetrics
//    que calcula Core/metrics) a un archivo, para guardarlos o abrirlos en
//    Excel. Es la mejora opcional 31 del plan.
//
//      .txt  Informe legible: por cada algoritmo, la tabla de procesos y las
//            métricas del sistema; si hay dos o más algoritmos, la tabla
//            comparativa y la conclusión automática (chooseBestAlgorithm).
//      .csv  Para Excel en español: separador punto y coma, coma decimal y
//            marca BOM para que se vean bien los acentos. Dos bloques
//            separados por una línea vacía: una fila por proceso y
//            algoritmo, y una fila de resumen por algoritmo con su posición.
//
//    Los números se escriben con formatDecimal (dos decimales), igual que en
//    el Panel de Resultados, así lo exportado coincide con lo que se ve.
//
//    Uso desde la interfaz:
//      std::string error = ResultExporter::save(ruta, resultados, "Conjunto 1");
//      if (!error.empty()) mostrar el error;   // "" = se guardó bien
// =============================================================================
#pragma once

#include "Core/metrics.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace ResultExporter {

// Escribe el informe en texto. 'title' (opcional) describe qué se simuló,
// por ejemplo "Conjunto 1"; va en la cabecera del informe.
void writeText(std::ostream& out, const std::vector<SystemMetrics>& results,
               const std::string& title = "");

// Escribe los resultados en formato CSV para Excel (ver la cabecera).
void writeCsv(std::ostream& out, const std::vector<SystemMetrics>& results);

// Guarda en 'path' eligiendo el formato por la extensión (.txt o .csv, sin
// importar mayúsculas). Devuelve "" si se guardó o el mensaje de error: sin
// resultados, extensión no admitida o archivo que no se pudo crear.
std::string save(const std::string& path, const std::vector<SystemMetrics>& results,
                 const std::string& title = "");

}  // namespace ResultExporter
