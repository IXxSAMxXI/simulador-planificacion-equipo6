# Revisión de comentarios del código (Componente 4)

**Equipo 6 · Revisó: José Oropeza (Guardián de Pruebas y Archivos)** · 19/12/2026 · Punto 24 del plan

Criterio de la rúbrica (Componente 4): cabecera en cada archivo y comentarios en las funciones principales, los algoritmos y las estructuras de datos.

## 1. Resultado

Se revisaron los **26 archivos** de código que había en `main` (`Core/`, `Core/algorithms/`, `Utils/`, `tests/` y `demo/`) y, el mismo día, los 5 de la interfaz (`main.cpp` y `UI/`). Desde entonces se agregó `Utils/result_exporter.h/.cpp`, ya con sus comentarios.

| Archivo | Responsable | Cabecera | Algoritmo y estructura de datos | Funciones | Observación |
|---|---|---|---|---|---|
| `Core/process.h/.cpp` | Nadibeth | ✅ | ✅ modelo de estados con diagrama | ✅ | — |
| `Core/scheduler.h/.cpp` | Nadibeth | ✅ | ✅ patrón método plantilla | ✅ | Se documentaron 4 funciones privadas (ver 2.1) |
| `Core/algorithms/fcfs.h/.cpp` | Nadibeth | ✅ | ✅ con referencia a Tanenbaum | ✅ | — |
| `Core/algorithms/sjf.h/.cpp` | Nadibeth | ✅ | ✅ desempates | ✅ | — |
| `Core/algorithms/round_robin.h/.cpp` | Samuel | ✅ | ✅ `std::queue`, pasos y complejidad | ✅ | Muy completo |
| `Core/algorithms/priority.h/.cpp` | Samuel | ✅ | ✅ orden total, pasos y complejidad | ✅ | Muy completo |
| `Core/algorithms/srtf.h/.cpp` | Samuel | ✅ | ✅ pasos, justificación y complejidad | ✅ | Muy completo |
| `Core/metrics.h/.cpp` | Paola | ✅ | ✅ fórmulas y criterio del mejor | ✅ | **Fallo de redondeo corregido** (ver 2.2) |
| `Utils/file_handler.h/.cpp` | José | ✅ | ✅ formato y política de errores | ✅ | — |
| `Utils/process_generator.h/.cpp` | José | ✅ | ✅ `mt19937` y semilla | ✅ | — |
| `tests/*.cpp` (4 archivos) | Todos | ✅ | ✅ qué se prueba y uso | ✅ | — |
| `demo/*.cpp` (2 archivos) | Nadibeth, Samuel | ✅ | ✅ | ✅ | — |
| `main.cpp` | Franco | ✅ | — | ✅ | — |
| `UI/interface.h/.cpp` | Franco | ✅ | ✅ | ✅ | Se documentaron las funciones del `.cpp` (ver 2.3) |
| `UI/results_display.h/.cpp` | Franco | ✅ | ✅ Gantt por filas | ✅ | Se explicó el cálculo del Gantt (ver 2.3) |

Las únicas declaraciones sin comentario propio son *getters* de una línea (`arrivalTime()`, `quantum()`…) y las tres funciones que cada algoritmo redefine (`name()`, `isPreemptive()`, `schedule()`), que ya están explicadas en la clase base `Scheduler`. No hace falta repetirlas.

## 2. Cambios hechos en esta revisión

### 2.1 `Core/scheduler.h`

Se agregó un comentario a las 4 funciones privadas del motor que no lo tenían: `validateInput`, `verifyResult`, `addSlice` y `logEvent`. Los textos se cotejaron con su implementación en `scheduler.cpp`.

### 2.2 `Core/metrics.cpp` · fallo de redondeo (bitácora, fallo 1)

Al revisar el comentario de `formatDecimal` se encontró que el redondeo a dos decimales no siempre coincidía con el de Excel.

- **Causa:** un promedio como 23/40 = 0,575 no tiene representación binaria exacta (vale 0,57499999…). Al multiplicarlo por 100 queda en 57,4999…, y `llround()` lo bajaba a 57: se mostraba **«0,57» en vez de 0,58**.
- **Alcance:** solo con listas de 40 u 80 procesos, que el generador aleatorio permite (hasta 100). Barriendo todos los promedios k/n con n ≤ 100 había **574 casos** distintos de Excel. Con los conjuntos 1-3 no ocurre, por eso la validación con Excel dio 21 de 21.
- **Corrección:** `toHundredths()` suma un margen relativo de 1e-12 antes de redondear. Es mucho mayor que el error del `double` y mucho menor que la distancia mínima entre un promedio real y la mitad, así que solo corrige esos casos. Como la misma función se usa para comparar algoritmos, el criterio del mejor algoritmo sigue siendo coherente con lo que se muestra.
- **Prueba nueva** en `tests/test_metrics.cpp`: compara `formatDecimal` con el redondeo exacto «mitad hacia arriba» en todos los k/n con n ≤ 100. Falla con el código anterior y pasa con el nuevo.

### 2.3 Interfaz (`UI/`), 19/12/2026

`UI/interface.cpp` tenía 6 comentarios en 1018 líneas. Las declaraciones del `.h` sí estaban explicadas, pero en el `.cpp` no se veía qué hace cada función. Se agregaron, **solo como comentarios** (el diff no cambia ninguna línea de código):

- una descripción de la estructura de la clase en la cabecera;
- un comentario antes de cada una de las 25 funciones del menú y de lectura de datos, y de `trim` y `parseStrictUint32`;
- en `UI/results_display.cpp`, cómo se calcula el ancho de cada bloque del Gantt y cómo se reparte en filas.

## 3. Pendiente

- Nada. Si alguien agrega un archivo nuevo, debe traer cabecera y comentarios en sus funciones principales.
