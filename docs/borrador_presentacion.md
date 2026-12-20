<!-- =========================================================================
  GUION DE DIAPOSITIVAS (fuente textual de docs/presentacion.pdf)
  Responsable  : Samuel Parra (Estratega de Turnos) - Equipo 6
  Versión      : 1.0 (20/12/2026) — alineada con docs/guion_demo.md v0.3,
                 docs/metricas.md, docs/bitacora_pruebas.md y bin/simulador.exe
  Restricción  : Máximo 15 diapositivas · Demo en vivo de 15 min (§11.4)
  Total        : 14 diapositivas (PDF final en docs/presentacion.pdf)
========================================================================= -->

# Guion de Diapositivas · Equipo 6
## Simulador de Algoritmos de Planificación de CPU con Análisis de Rendimiento

> **PDF final listo para entrega y empaquetado (`empaquetar.bat`):** `docs/presentacion.pdf` (14 diapositivas en formato 16:9, dentro del límite máximo de 15 del enunciado §11.4).  
> Todas las cifras coinciden 100 % con `bin\simulador.exe`, `docs/guion_demo.md` (v0.3), `docs/validacion_metricas.xlsx` y `docs/bitacora_pruebas.md`.

---

## Diapositiva 1 · Portada
- **Título:** Simulador de Algoritmos de Planificación de CPU con Análisis de Rendimiento
- **Subtítulo:** Unidad 4 · Administración del Procesador · Sistemas Operativos
- **Institución:** Universidad Católica Andrés Bello (UCAB) · Facultad de Ingeniería · Escuela de Ingeniería Informática
- **Profesor:** Ing. Gustavo Lara Jr.
- **Equipo 6:**
  - Nadibeth Buiz — *Arquitecta de Planificación*
  - Samuel Parra — *Estratega de Turnos*
  - Paola Zambrano — *Analista de Rendimiento*
  - Franco Luca Medina — *Diseñador de la Consola*
  - José Oropeza — *Guardián de Pruebas y Archivos*

---

## Diapositiva 2 · Problema, Objetivo y Alcance
- **El problema:** un sistema operativo decide en cada instante qué proceso usa la CPU; cada política cambia los tiempos de espera, retorno, respuesta y los cambios de contexto.
- **Alcance entregado:**
  - **4 algoritmos obligatorios + 1 opcional (bonificación):** FCFS, SJF (no apropiativo), Round Robin (quantum configurable), Prioridades (con y sin desalojo) y SRTF — **8 variantes comparables**.
  - **6 métricas obligatorias + 3 adicionales** a dos decimales y **conclusión automática** del mejor algoritmo.
  - **Consola interactiva avanzada** en C++17 (Gantt en texto, tablas, gráficos de barras, traza de estados y exportación a `.txt` y `.csv`).
  - **Validación:** **1 047** comprobaciones unitarias + **119** integradas + **21/21** corridas en Excel + **6 000** listas aleatorias.

---

## Diapositiva 3 · Entorno Tecnológico y Arquitectura Modular
- **Plataforma:** Windows 11 x64 (entrega y demostración) · desarrollo compatible en macOS.
- **Stack:** **C++17** (`ISO/IEC 14882:2017`), biblioteca estándar STL y `<windows.h>` aislado con `#ifdef _WIN32` para UTF-8 y colores ANSI (sin librerías gráficas externas).
- **Compilación:** VS Code + **CMake** (`CMakeLists.txt`) + `build.bat` (MSVC `/W4 /permissive- /utf-8` y Clang/GCC `-Wall -Wextra -Wpedantic`).
- **Arquitectura modular:** `data/` + `Utils/` (`file_handler`, `process_generator`, `result_exporter`) → `Core/` (`process`, `scheduler`, 5 algoritmos, `metrics`) → `UI/` (`interface`, `results_display`) + `main.cpp`.

---

## Diapositiva 4 · Motor Base, FCFS y SJF (Nadibeth)
- **Modelo de estados estricto (`Process`):** `Nuevo → Listo → Ejecutando ⇄ Listo → Terminado`; transiciones inválidas bloqueadas con excepción y traza completa en `events`.
- **Patrón *Método Plantilla* (`Scheduler`):** `run()` valida entradas, copia la lista original, ejecuta `schedule()` y verifica invariantes (todos terminados, Gantt continuo, ráfagas exactas). Conteo automático de `contextSwitches` y `startTime()`.
- **FCFS:** cola FIFO (`std::queue`), sin inanición, sensible al efecto convoy.
- **SJF no apropiativo:** menor ráfaga disponible; desempates por llegada y orden de la lista.
- **Verificación:** `test_core` — **90/90** comprobaciones correctas.

---

## Diapositiva 5 · Round Robin, Prioridades y SRTF (Samuel)
- **Round Robin (`round_robin.cpp`):** cola FIFO (`std::queue`), quantum configurable dinámicamente (`setQuantum` / `validateQuantum`, $> 0$; probados `q = 2, 4, 6`). **Convención A:** si un proceso llega justo cuando otro agota su quantum, entra primero el que llega; si no hay nadie más listo, sigue en CPU sin desalojo.
- **Prioridades (`priority.cpp`):** soporta **con desalojo y sin desalojo** (`setPreemptive`). **Número menor = prioridad más alta** (`0` máxima); desempates por llegada y orden de lista; un empate **no** desaloja.
- **SRTF (`srtf.cpp`, bonificación FAQ 1):** SJF apropiativo por `remainingTime()`; salta a la próxima llegada o finalización y solo desaloja ante tiempo restante estrictamente menor.
- **Verificación:** `test_turnos` — **351/351** comprobaciones (Conjuntos 1, 2 y 3).

---

## Diapositiva 6 · Métricas, Conclusión Automática y Excel (Paola)
- **6 métricas obligatorias (dos decimales):** Retorno (`fin − llegada`), Espera (`retorno − ráfaga`), Respuesta (`1.ª ejecución − llegada`), Retorno promedio, Espera promedio y Uso de CPU (`ocupada / total × 100 %`, desde `t = 0`).
- **Métricas adicionales:** Respuesta promedio, Cambios de contexto y Rendimiento (*throughput*).
- **Criterio de `chooseBestAlgorithm()` (`Core/metrics.cpp`):**
  1. **Menor espera promedio** (métrica principal: la ráfaga es fija; solo cambia cuánto espera en cola).
  2. Desempate: **menor retorno promedio**.
  3. Desempate: **menor respuesta promedio** (interactividad).
  4. Desempate: **menos cambios de contexto** (menos sobrecarga del SO).
  5. Si todo coincide a dos decimales: **empate** informado explícitamente.
- **Validación:** `test_metrics` **447/447** + `docs/validacion_metricas.xlsx`: **21/21 corridas y 105/105 procesos coinciden 100 %**.

---

## Diapositiva 7 · Archivos, Exportación e Interfaz de Consola (José y Franco)
- **Utilidades (`Utils/`):**
  - `FileHandler`: formato `ID llegada ráfaga [prioridad]`, comentarios `#`; en `ejemplo_con_errores.txt` informa las 7 líneas inválidas con número y motivo sin cerrar el programa y ofrece cargar las 3 válidas.
  - `ProcessGenerator`: creación/edición manual y generación aleatoria con `<random>` y **semilla reproducible** (ej. semilla `6` en la demo).
  - `ResultExporter`: exporta informes `.txt` y tablas `.csv` para Excel.
- **Interfaz (`main.cpp`, `UI/interface`, `UI/results_display`):**
  - Panel de Control con 5 módulos: gestionar procesos, simular algoritmo individual (tecla `T` traza de estados), comparar 4 obligatorios u 8 variantes (gráficos de barras, ganador `★`, tecla `G` Gantt), configurar quantum/modalidad/colores y exportar resultados.
  - Colores ANSI + UTF-8 nativos en Windows 11 (`#ifdef _WIN32`) y lectura segura por línea (nunca se cierra ante entradas inválidas).

---

## Diapositiva 8 · Comparación de Resultados — Conjunto 1 (Procesos Básicos)
- **Entrada (`data/conjunto1.txt`):** `P1(0,8,3)`, `P2(1,4,1)`, `P3(2,9,4)`, `P4(3,5,2)` · Uso de CPU: **100,00 %** (`26 / 26`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 15,25 | 8,75 | 8,75 | 3 |
| SJF (no aprop.) | 14,25 | 7,75 | 7,75 | 3 |
| Round Robin (`q = 2`) | **19,25** | **12,75** | **2,00** | 12 |
| Round Robin (`q = 4`) | **18,25** | **11,75** | **4,50** | 7 |
| Round Robin (`q = 6`) | 18,50 | 12,00 | 6,50 | 5 |
| Prioridades sin desalojo | 14,25 | 7,75 | 7,75 | 3 |
| Prioridades con desalojo ★ | **13,00** | **6,50** | 4,25 | 4 |
| SRTF (opcional) ★ | **13,00** | **6,50** | 4,25 | 4 |

- **Observación:** con los 8 algoritmos hay **empate** en la conclusión automática entre Prioridades con desalojo y SRTF (`6,50` espera); Round Robin `q = 2` obtiene la mejor respuesta (**2,00**).

---

## Diapositiva 9 · Efecto del Quantum en Round Robin (Conjunto 1 · Tramo de Samuel)
- Contraste visual de Gantt y métricas sobre `conjunto1.txt`:
  - **`q = 2`:** retorno **19,25** · espera **12,75** · respuesta **2,00** · **12** cambios de contexto.
  - **`q = 4`:** retorno **18,25** · espera **11,75** · respuesta **4,50** · **7** cambios de contexto.
  - **`q = 6`:** retorno **18,50** · espera **12,00** · respuesta **6,50** · **5** cambios de contexto.
- **Conclusión del tramo:** un quantum menor mejora drásticamente la respuesta interactiva (`2,00` vs `4,50`), pero multiplica los cambios de contexto (`12` vs `7`); un quantum muy grande aproxima a FCFS.

---

## Diapositiva 10 · Comparación de Resultados — Conjunto 2 (Procesos Variados)
- **Entrada (`data/conjunto2.txt`):** `P1(0,10,2)`, `P2(2,3,1)`, `P3(4,6,3)`, `P4(6,1,1)`, `P5(8,4,2)` · Uso de CPU: **100,00 %** (`24 / 24`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 13,20 | 8,40 | 8,40 | 4 |
| SJF (no aprop.) | 11,40 | 6,60 | 6,60 | 4 |
| Round Robin (`q = 2`) | 13,00 | 8,20 | 1,80 | 12 |
| Round Robin (`q = 4`) | 13,80 | 9,00 | 4,40 | 7 |
| Round Robin (`q = 6`) | 12,80 | 8,00 | 6,00 | 5 |
| Prioridades sin desalojo | **11,80** | **7,00** | 7,00 | 4 |
| Prioridades con desalojo (★ 4 oblig.) | **9,60** | **4,80** | 4,00 | 6 |
| **SRTF (★ 8 variantes)** | **8,80** | **4,00** | **1,00** | 6 |

- **Destacado del tramo de Samuel:** en Prioridades con desalojo, `P2` (prio 1) desaloja a `P1` en `t = 2`, y en `t = 8` `P5` (prio 2) empata con `P1` y **no** lo desaloja (`9,60 / 4,80` frente a `11,80 / 7,00` sin desalojo). **SRTF** logra la menor espera de todos: **4,00**.

---

## Diapositiva 11 · Comparación de Resultados — Conjunto 3 (Caso Propio)
- **Entrada (`data/conjunto3.txt`):** `P1(0,3,2)`, `P2(0,3,1)`, `P3(9,2,3)`, `P4(9,4,1)`, `P5(10,2,2)`, `P6(11,2,0)` · Tramo `IDLE[6-9]` → Uso de CPU: **84,21 %** (`16 / 19`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 5,33 | 2,67 | 2,67 | 5 |
| **SJF (★)** | **4,67** | **2,00** | 2,00 | 5 |
| Round Robin (`q = 2`) | 5,67 | 3,00 | **1,83** | 8 |
| Round Robin (`q = 4` y `q = 6`) | 5,33 | 2,67 | 2,67 | 5 |
| Prioridades sin desalojo | 5,67 | 3,00 | 3,00 | 5 |
| Prioridades con desalojo | 5,67 | 3,00 | 2,67 | 6 |
| **SRTF (★)** | **4,67** | **2,00** | 2,00 | 5 |

- **Casos extremos cubiertos:** CPU ociosa (`IDLE[6-9]`), llegadas simultáneas (`P1/P2` en `t = 0`, `P3/P4` en `t = 9`), desalojo en `t = 11` (`P6` prioridad 0 sobre `P4`) y equivalencia de RR (`q ≥ 4`) con FCFS.

---

## Diapositiva 12 · Validación Exhaustiva, Bitácora y Empaquetado
- **1 047 / 1 047 comprobaciones unitarias** (`test_core` 90 · `test_utils` 159 · `test_turnos` 351 · `test_metrics` 447), **0 advertencias** en MSVC `/W4` y GCC/Clang estrictos.
- **119 / 119 pruebas integradas** sobre `bin\simulador.exe` (`tools/prueba_integrada.py`), exportando CSV y cotejando fila por fila.
- **Validación cruzada:** `21/21` corridas y `105/105` procesos en `docs/validacion_metricas.xlsx` + **6 000 listas aleatorias** contra referencia independiente sin diferencias.
- **Bitácora (`docs/bitacora_pruebas.md`):** Fallo #1 de redondeo (`23/40 = 0,575 → 0,58`) detectado y corregido; Fallo #2 de presentación extrema documentado (baja gravedad).
- **Empaquetado (`empaquetar.bat`):** compila, ejecuta las 4 pruebas y genera `dist\SimuladorPlanificacion_Equipo6.zip` con `simulador.exe`, `data\`, manual, `presentacion.pdf` y `LEEME.txt`.

---

## Diapositiva 13 · Guion de la Demostración en Vivo (15 minutos)
Alineado con `docs/guion_demo.md` (v0.3) · **Franco opera el teclado durante toda la demo:**
- **0:00 – 1:00 · Samuel:** Presentación del equipo, problema y alcance (diapositivas 1–2).
- **1:00 – 3:30 · José:** `conjunto1.txt`, `ejemplo_con_errores.txt` (7 errores + 3 válidos) y generación aleatoria con semilla `6`.
- **3:30 – 6:00 · Nadibeth:** FCFS y SJF sobre Conjuntos 1 y 3 (`IDLE[6-9]`, CPU `84,21 %`, tecla `T` traza).
- **6:00 – 9:00 · Samuel:** Round Robin (`q = 2` vs `q = 4`) en Conjunto 1, Prioridades con/sin desalojo y SRTF en Conjunto 2.
- **9:00 – 11:30 · Paola:** Comparación de 8 variantes (`menú 3 → 2`), gráficos, conclusión automática (`SRTF 4,00`) y validación en Excel.
- **11:30 – 13:00 · Franco:** Robustez ante entradas inválidas, exportación a `.csv` y consola ANSI/UTF-8.
- **13:00 – 14:00 · José:** Conclusiones y lecciones aprendidas (+ **1 min** de margen para preguntas).

---

## Diapositiva 14 · Conclusiones y Lecciones Aprendidas
- **Conclusiones técnicas:**
  - Ningún algoritmo gana siempre: depende de la carga y del objetivo (**SJF/SRTF** minimizan espera promedio; **Prioridades** atiende tareas críticas con riesgo de inanición; **Round Robin** mejora la respuesta a cambio de cambios de contexto).
  - Fijar convenciones explícitas (llegada simultánea con fin de quantum, prioridad menor = más alta, empate sin desalojo) cambia los resultados y debe definirse antes de codificar.
- **Lecciones aprendidas del equipo:**
  - Contratos claros en cabeceras (`process.h`, `scheduler.h`, `metrics.h`) permitieron trabajar los 5 módulos en paralelo sin bloqueos.
  - Contrastar contra Excel, scripts en Python y 1 166 pruebas detectó incluso errores sutiles de redondeo (`0,575`).
  - Flujo de ramas y PRs revisados por otro integrante (15 PRs integrados) mantuvo `main` siempre compilable y sin regresiones.
