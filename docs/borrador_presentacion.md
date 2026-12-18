<!-- =========================================================================
  BORRADOR DE LA PRESENTACIÓN (Fase 4 - Responsabilidad secundaria)
  Autor del borrador : Samuel Parra (Estratega de Turnos) - Equipo 6
  Destinatarios      : Franco Luca Medina (Diseñador - diseño visual de slides)
                       José Oropeza (Guardián - alineación final con guion_demo.md)
  Restricciones      : Máximo 15 diapositivas · Demo en vivo de 15 min (Enunciado §11.4)
  Total propuesto    : 13 diapositivas (alineado con docs/guion_demo.md)
  Instrucciones      : Reemplazar las etiquetas ⟦CAPTURA ...⟧ y ⟦PENDIENTE: ...⟧
                       antes de exportar a PowerPoint / Canva / Google Slides.
========================================================================= -->

# Borrador de Presentación (Diapositivas)
## Simulador de Algoritmos de Planificación de CPU con Análisis de Rendimiento · Equipo 6

> **Base:** Enunciado (§11.4, máximo 15 diapositivas y demo en vivo de 15 min) y `docs/guion_demo.md` (turnos de los 5 integrantes).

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
- **Visual sugerido:** Logo UCAB + barra de Gantt minimalista.

---

## Diapositiva 2 · Objetivo y Alcance del Proyecto
- **Problema:** un sistema operativo debe decidir en cada instante qué proceso recibe la CPU, y cada política produce distintos tiempos de espera, respuesta y cambios de contexto.
- **Alcance implementado:**
  - **4 algoritmos obligatorios:** FCFS, SJF (no apropiativo), Round Robin (quantum configurable) y Prioridades (no apropiativo y apropiativo).
  - **1 algoritmo adicional (bonificación, FAQ 1):** **SRTF** (*Shortest Remaining Time First*, SJF apropiativo).
  - **6 métricas obligatorias** a dos decimales + **cambios de contexto** como métrica adicional.
  - **Visualización en consola:** Diagrama de Gantt textual (con tramos `IDLE`), tablas por proceso, tabla comparativa, gráficos de barras y conclusión automática.
  - **Validación:** 3 conjuntos de prueba (`data/conjunto1-3.txt`), `ejemplo_con_errores.txt`, hoja en Excel y pruebas unitarias automáticas.

---

## Diapositiva 3 · Entorno Tecnológico y Decisiones de Diseño
- **Plataforma oficial:** Windows 11 (x64) para entrega y demostración.
- **Lenguaje:** **C++17** (`ISO/IEC 14882:2017`) — compilación nativa, contenedores STL (`std::vector`, `std::queue`, `<algorithm>`, `<random>`).
- **Herramientas:** Visual Studio Code + **CMake** (`CMakeLists.txt` unificado) con **MSVC Build Tools x64** (`/W4 /permissive- /utf-8`) en Windows y **Apple Clang** (`-Wall -Wextra -Wpedantic`) en macOS; alternativa `build.bat`.
- **Sin dependencias externas pesadas:** biblioteca estándar C++17 y `<windows.h>` aislado con `#ifdef _WIN32` para UTF-8 y colores ANSI (Dear ImGui descartado en §2.4.3 del anteproyecto).

---

## Diapositiva 4 · Arquitectura Modular y Flujo de Trabajo
- **Estructura del repositorio (Enunciado §4.1):**
  - `Core/`: `process`, `scheduler`, `metrics` y `algorithms/` (`fcfs`, `sjf`, `round_robin`, `priority`, `srtf`).
  - `Utils/`: `file_handler` (lectura tolerante a errores) y `process_generator` (manual y aleatorio con semilla).
  - `UI/` + `main.cpp`: Panel de Control y visualización en consola.
  - `data/`, `tests/`, `docs/` y `tools/`.
- **Patrón *Método Plantilla* en `Scheduler`:** `run()` valida entradas, copia la lista original, ejecuta `schedule()` y verifica invariantes (todos terminados, Gantt continuo, ráfagas exactas).
- **Colaboración en GitHub:** una rama por integrante y *pull requests* revisados por otro miembro (nadie une su propio PR).
- **Visual sugerido:** Diagrama de bloques `Utils → Core (Scheduler + Algoritmos + Metrics) → UI`.

---

## Diapositiva 5 · Motor Base, FCFS y SJF (Nadibeth)
- **Modelo de estados estricto en `Process`:** `Nuevo → Listo → Ejecutando ⇄ Listo → Terminado`; toda transición queda en la traza `events`.
- **Herramientas compartidas:** `admitArrivals()`, `runProcess()`, `preempt()`, `idleUntilNextArrival()`, conteo automático de `contextSwitches` y `startTime()` en el primer despacho.
- **FCFS:** cola FIFO (`std::queue`), simple y sin inanición, sensible al efecto convoy.
- **SJF no apropiativo:** elige la menor ráfaga disponible; desempates por llegada y orden de la lista.
- **Pruebas:** `test_core` — **17 pruebas (90/90 comprobaciones)** sin advertencias.

---

## Diapositiva 6 · Round Robin, Prioridades y SRTF (Samuel)
- **Round Robin (`round_robin.cpp`):**
  - Cola FIFO con **quantum configurable dinámicamente** (`setQuantum`, validado $> 0$; probados `q = 2, 4, 6`).
  - **Convención A:** ante llegada simultánea con fin de quantum, entra primero el recién llegado; si no hay otros listos, el proceso sigue en CPU sin desalojo.
- **Prioridades (`priority.cpp`):**
  - Soporta **ambas modalidades** (no apropiativa y apropiativa, `setPreemptive`).
  - **Número menor = prioridad más alta** (`0` es la máxima); desempates por llegada y orden de lista; un empate **no** desaloja.
- **SRTF (`srtf.cpp`, opcional):**
  - SJF apropiativo por `remainingTime()`; salta a la próxima llegada o finalización y solo desaloja ante un tiempo restante estrictamente menor.
- **Pruebas:** `test_turnos` — **32 pruebas (351 comprobaciones)** verificadas contra los Conjuntos 1, 2 y 3 y los scripts independientes de `docs/`.

---

## Diapositiva 7 · Carga de Archivos, Generación y Métricas (José y Paola)
- **Lectura segura (`Utils/file_handler.cpp`):** formato `ID llegada ráfaga [prioridad]`, comentarios `#`, tolerante a errores sin detener el programa (`ejemplo_con_errores.txt`: 7 errores reportados línea a línea, 3 válidos cargados).
- **Generación (`Utils/process_generator.cpp`):** manual (con `suggestId`, edición y eliminación) y aleatoria con `<random>` y semilla reproducible (`test_utils`: **23 pruebas, 110/110**).
- **Métricas (`Core/metrics.cpp`, dos decimales):** Retorno, Espera, Respuesta, Promedios, Uso de CPU (desde $t = 0$) y Cambios de contexto.
- **Conclusión automática:** `⟦PENDIENTE: criterio principal y desempate definido por Paola⟧` · Validado 100 % contra Excel.

---

## Diapositiva 8 · Interfaz de Consola y Visualización (Franco)
- **Panel de Control (`UI/interface.cpp`):** selección individual o comparativa, configuración validada de quantum y modalidad de prioridades, gestión de procesos y recuperación limpia ante entradas inválidas.
- **Visualización (`UI/results_display.cpp`):** Diagrama de Gantt textual con tramos `IDLE`, tabla por proceso, tabla comparativa, gráficos de barras y conclusión automática con UTF-8 y colores ANSI en Windows 11.
- **Visual sugerido:** `⟦CAPTURA: Panel de Control y salida comparativa en consola⟧`.

---

## Diapositiva 9 · Comparación de Resultados — Conjunto 1 (Procesos Básicos)
- **Entrada (`data/conjunto1.txt`):** `P1(0,8,3)`, `P2(1,4,1)`, `P3(2,9,4)`, `P4(3,5,2)` · Uso de CPU: **100,00 %** (`26 / 26`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 15,25 | 8,75 | 8,75 | 3 |
| SJF (no aprop.) | 14,25 | 7,75 | 7,75 | 3 |
| Round Robin (`q=2`, conv. A) | 19,25 | 12,75 | **2,00** | 12 |
| Round Robin (`q=4`) | 18,25 | 11,75 | 4,50 | 7 |
| Round Robin (`q=6`) | 18,50 | 12,00 | 6,50 | 5 |
| Prioridad (no aprop.) | 14,25 | 7,75 | 7,75 | 3 |
| Prioridad (aprop.) | **13,00** | **6,50** | 4,25 | 4 |
| **SRTF (opcional)** | **13,00** | **6,50** | 4,25 | 4 |

- **Lectura:** Prioridad apropiativa y SRTF minimizan retorno/espera al desalojar a `P1` en $t = 1$; Round Robin (`q = 2`) logra la mejor respuesta (**2,00**) a costa de 12 cambios de contexto.

---

## Diapositiva 10 · Comparación de Resultados — Conjunto 2 (Procesos Variados)
- **Entrada (`data/conjunto2.txt`):** `P1(0,10,2)`, `P2(2,3,1)`, `P3(4,6,3)`, `P4(6,1,1)`, `P5(8,4,2)` · Uso de CPU: **100,00 %** (`24 / 24`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 13,20 | 8,40 | 8,40 | 4 |
| SJF (no aprop.) | 11,40 | 6,60 | 6,60 | 4 |
| Round Robin (`q=2`, conv. A) | 13,00 | 8,20 | 1,80 | 12 |
| Round Robin (`q=4`, conv. A) | 13,80 | 9,00 | 4,40 | 7 |
| Round Robin (`q=6`, conv. A) | 12,80 | 8,00 | 6,00 | 5 |
| Prioridad (no aprop.) | 11,80 | 7,00 | 7,00 | 4 |
| Prioridad (aprop.) | 9,60 | 4,80 | 4,00 | 6 |
| **SRTF (opcional)** | **8,80** | **4,00** | **1,00** | 6 |

- **Lectura:** **SRTF** confirma su optimalidad teórica (**8,80 / 4,00 / 1,00**); entre los 4 obligatorios lidera **Prioridad apropiativa** (**9,60 / 4,80**). En Round Robin, `q = 4` (13,80) rinde peor que `q = 2` y `q = 6` por el encaje entre quantum y ráfagas.

---

## Diapositiva 11 · Comparación de Resultados — Conjunto 3 (Caso Propio del Equipo)
- **Entrada (`data/conjunto3.txt`):** `P1(0,3,2)`, `P2(0,3,1)`, `P3(9,2,3)`, `P4(9,4,1)`, `P5(10,2,2)`, `P6(11,2,0)` · Tramo `IDLE[6-9]` → Uso de CPU: **84,21 %** (`16 / 19`).

| Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---:|---:|---:|---:|
| FCFS | 5,33 | 2,67 | 2,67 | 5 |
| SJF (no aprop.) | **4,67** | **2,00** | 2,00 | 5 |
| Round Robin (`q=2`) | 5,67 | 3,00 | **1,83** | 8 |
| Round Robin (`q=4` y `q=6`) | 5,33 | 2,67 | 2,67 | 5 |
| Prioridad (no aprop.) | 5,67 | 3,00 | 3,00 | 5 |
| Prioridad (aprop.) | 5,67 | 3,00 | 2,67 | 6 |
| **SRTF (opcional)** | **4,67** | **2,00** | 2,00 | 5 |

- **Casos cubiertos:** CPU ociosa (`IDLE[6-9]`), llegadas simultáneas (`P1/P2` en $t=0$, `P3/P4` en $t=9$), desalojo de `P4` por `P6` (prioridad 0) en $t=11$, y equivalencia de RR (`q ≥ 4`) con FCFS cuando ninguna ráfaga supera el quantum.

---

## Diapositiva 12 · Demostración en Vivo (Guion de 15 minutos)
Alineado con `docs/guion_demo.md` (**Franco opera el teclado durante toda la demo**):
1. **0:00 – 1:00 · Samuel:** apertura del equipo, problema y alcance (diapositivas 1–2).
2. **1:00 – 3:30 · José:** carga de `conjunto1.txt`, tolerancia a fallos con `ejemplo_con_errores.txt` y generación aleatoria con semilla.
3. **3:30 – 6:00 · Nadibeth:** FCFS y SJF sobre `conjunto1.txt` y `conjunto3.txt` (empates, `IDLE` y uso de CPU 84,21 %).
4. **6:00 – 9:00 · Samuel:** Round Robin (`q = 2` vs `q = 4`), Prioridades y SRTF sobre `conjunto1.txt` y `conjunto2.txt`.
5. **9:00 – 11:30 · Paola:** comparación de algoritmos, gráficos, conclusión automática y validación con Excel.
6. **11:30 – 13:00 · Franco:** pruebas de robustez ante entradas inválidas y consola ANSI/UTF-8.
7. **13:00 – 14:00 · José:** conclusiones y lecciones aprendidas (+ **1 min** de margen para preguntas).

---

## Diapositiva 13 · Conclusiones y Lecciones Aprendidas
- **Conclusiones técnicas:**
  - Ningún algoritmo gana en todos los criterios: **SJF / SRTF** minimizan la espera promedio, **Round Robin** mejora la latencia de respuesta a cambio de más cambios de contexto, y **Prioridades** atiende tareas críticas con riesgo de inanición en baja prioridad.
  - La elección de convenciones (llegada simultánea con fin de quantum, prioridad menor = más alta, empate sin desalojo) cambia los resultados y debe definirse explícitamente.
- **Lecciones aprendidas:**
  - Fijar contratos en las cabeceras (`process.h`, `scheduler.h`) permitió desarrollar motor, algoritmos, archivos e interfaz en paralelo.
  - Cotejar el código C++ contra cálculos independientes (Excel y scripts de `tools/`) más pruebas automáticas (`test_core`, `test_utils`, `test_turnos`) garantizó 100 % de exactitud.
  - Usar ramas y *pull requests* revisados por otro integrante evitó romper módulos que ya funcionaban.
