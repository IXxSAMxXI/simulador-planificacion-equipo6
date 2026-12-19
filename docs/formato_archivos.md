# Formato de los archivos de procesos y conjuntos de prueba

**Equipo 6 · Responsable: José Oropeza (Guardián de Pruebas y Archivos)**
Código: `Utils/file_handler.h/.cpp` · Datos: carpeta `data/` · Pruebas: `tests/test_utils.cpp`

## 1. Formato

Archivo de texto plano (UTF-8 o ASCII), **un proceso por línea**:

```
ID  llegada  ráfaga  [prioridad]
```

| Campo | Regla |
|---|---|
| ID | Obligatorio y único en el archivo. Sin espacios, comas ni punto y coma. |
| llegada | Entero ≥ 0. |
| ráfaga | Entero > 0. |
| prioridad | Entero ≥ 0. **Opcional**: si se omite vale 0. La convención (si el número menor es la prioridad más alta) está pendiente de decidir con el Estratega; los conjuntos usan «menor = más alta». |

- Separadores: espacios, tabuladores, comas o punto y coma (se pueden mezclar). Con comas o punto y coma, `,,` o una coma al final son un **campo vacío** y se informan como error.
- Las líneas vacías y las que empiezan con `#` se ignoran (comentarios).
- Se acepta una fila de títulos sin `#` si es la primera línea de datos y empieza con `ID` (por ejemplo `ID Llegada Ráfaga Prioridad`).
- Se aceptan saltos de línea de Windows (CRLF) y la marca BOM que agrega el Bloc de notas.

Ejemplo:

```
# ID   Llegada  Ráfaga  Prioridad
P1     0        8       3
P2,    1,       4,      1
```

## 2. Qué pasa con un archivo con errores

El programa **no se detiene** (criterio de la Fase 2). `FileHandler::loadProcesses(ruta)` devuelve un `LoadResult`:

| Campo | Contenido |
|---|---|
| `processes` | Procesos válidos, en el orden del archivo (el motor atiende las llegadas simultáneas en ese orden). |
| `errors` | Una entrada por línea con error: `lineNumber`, `text`, `message`. `toString()` da `Línea 8: <motivo>  ->  "<línea>"`. |
| `fileError` | El archivo no se pudo abrir o no trae ningún proceso. |
| `ok()` | Sin errores y con al menos un proceso. |
| `hasProcesses()` | Hay procesos válidos que se pueden simular aunque haya errores. |
| `errorReport()` | Todos los errores en un texto para mostrar. |

Errores detectados: campos de menos o de más, campo vacío, número con letras o decimales, número que no cabe en un `int`, llegada negativa, ráfaga 0 o negativa, prioridad negativa, ID inválido (regla de `Process::validate`) e ID repetido (se conserva el primero).

**Sugerencia para el Panel de Control (Franco):** si `ok()`, cargar; si `hasProcesses()` pero hay errores, mostrar `errorReport()` y preguntar si se simula con los válidos; si no, mostrar el error y volver al menú.

Otras funciones: `FileHandler::saveProcesses(ruta, lista)` guarda con el mismo formato (sirve para exportar una lista generada) y `FileHandler::formatHelp()` da un texto corto con estas reglas para la interfaz.

## 3. Generación de procesos (`Utils/process_generator.h`)

- **Manual:** `ProcessGenerator::addProcess`, `editProcess`, `removeProcess` validan los datos y que el ID no se repita; devuelven `""` o el mensaje de error. `suggestId(lista)` propone el siguiente ID libre (`P3` si existen `P1` y `P2`).
- **Aleatoria:** `ProcessGenerator gen(semilla); gen.generate(config, lista)`. `GeneratorConfig` fija cantidad (1-100) y rangos de llegada, ráfaga y prioridad (máximo 10 000). Los procesos salen ordenados por llegada y numerados `P1..Pn`; con `firstAtZero` (activo por omisión) el primero llega en t = 0. Con la misma semilla se obtiene la misma lista en el mismo compilador (MSVC y Clang pueden dar listas distintas); `gen.seed()` permite mostrarla para repetir una demostración.

## 4. Exportar resultados (`Utils/result_exporter.h`)

Mejora opcional (punto 31 del plan). Guarda los resultados de una o varias simulaciones para entregarlos o abrirlos en Excel:

```cpp
std::vector<SystemMetrics> resultados = {computeMetrics(fcfs.run(lista)), computeMetrics(sjf.run(lista))};
std::string error = ResultExporter::save("resultados.csv", resultados, "Conjunto 1");
if (!error.empty()) { /* mostrar el error; "" = se guardó bien */ }
```

- **`.txt`:** informe legible. Por cada algoritmo trae la tabla de procesos (llegada, ráfaga, prioridad, inicio, fin, retorno, espera, respuesta) y las métricas del sistema. Con dos o más algoritmos agrega la tabla comparativa de mejor a peor y la misma conclusión que muestra el Panel de Resultados.
- **`.csv`:** hecho para Excel en español: separador `;`, coma decimal y BOM UTF-8 para los acentos. Tiene dos bloques separados por una línea vacía: una fila por proceso y algoritmo, y una fila de resumen por algoritmo con su posición en la comparación.
- **Errores:** sin resultados, extensión distinta de `.txt`/`.csv` (no importan las mayúsculas) o archivo que no se pudo crear. En los tres casos devuelve el mensaje y no lanza excepciones.
- Los números salen con `formatDecimal`, así coinciden con los que se ven en pantalla. `writeText(flujo, …)` y `writeCsv(flujo, …)` escriben en cualquier flujo, por ejemplo para mostrar el informe en la consola.

## 5. Conjuntos de prueba y resultados esperados

Los conjuntos 1 y 2 son los del enunciado (sección 5.1); sus resultados de FCFS y SJF son los verificados en el README (Conjunto 1: 15,25 / 8,75 y 14,25 / 7,75; Conjunto 2: 13,20 / 8,40 y 11,40 / 6,60).

**Conjunto 3 (propio).** Cubre llegadas simultáneas (P1-P2 en t=0, P3-P4 en t=9), CPU ociosa (t=6 a 9), empates de ráfaga en SJF (P1/P2 con misma llegada; P5/P6 con distinta llegada) y empates de prioridad (P2/P4, P1/P5).

| ID | Llegada | Ráfaga | Prioridad |
|---|---|---|---|
| P1 | 0 | 3 | 2 |
| P2 | 0 | 3 | 1 |
| P3 | 9 | 2 | 3 |
| P4 | 9 | 4 | 1 |
| P5 | 10 | 2 | 2 |
| P6 | 11 | 2 | 0 |

Resultados calculados a mano y comprobados por `test_utils`:

| Algoritmo | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso de CPU |
|---|---|---|---|---|---|
| FCFS | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P4 11-15 · P5 15-17 · P6 17-19 | 5,33 | 2,67 | 2,67 | 84,21 % |
| SJF | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P5 11-13 · P6 13-15 · P4 15-19 | 4,67 | 2,00 | 2,00 | 84,21 % |

Por proceso (retorno / espera): FCFS P1 3/0, P2 6/3, P3 2/0, P4 6/2, P5 7/5, P6 8/6 · SJF P1 3/0, P2 6/3, P3 2/0, P4 10/6, P5 3/1, P6 4/2.

Los valores esperados de Round Robin (quantum 2, 4 y 6) y de Prioridades (con y sin desalojo) están en `docs/round_robin_esperado.md` y `docs/prioridades_esperado.md`; coinciden con el código y con la hoja de Excel de la Analista.

`data/ejemplo_con_errores.txt` tiene 3 líneas válidas (P1, P4, P7) y 7 con un error distinto cada una (líneas 8, 9, 11, 12, 13, 15 y 16), para la prueba de entradas inválidas y la demostración.
