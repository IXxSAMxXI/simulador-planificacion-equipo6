# Métricas de rendimiento y mejor algoritmo

**Equipo 6 · Responsable: Paola Zambrano (Analista de Rendimiento)** · 19/12/2026

## 1. Cómo se usa (para `results_display.cpp` y `main.cpp`)

```cpp
#include "Core/metrics.h"

ScheduleResult r = scheduler.run(procesos);          // cualquier algoritmo
SystemMetrics m  = computeMetrics(r);                 // o computeMetrics(r, "RR (q=4)")

for (const ProcessMetrics& p : m.processes)           // tabla por proceso
    std::cout << p.processId << "  " << p.turnaroundTime << "  "
              << p.waitingTime << "  " << p.responseTime << "\n";

std::cout << formatDecimal(m.avgWaitingTime)          // "8,75"
          << formatPercent(m.cpuUtilization);         // "84,21 %"

// Comparación: ejecutar varios algoritmos sobre los MISMOS procesos
AlgorithmComparison c = chooseBestAlgorithm({m1, m2, m3, m4});
std::cout << c.conclusion;                            // texto listo para mostrar
// c.ranking: de mejor a peor (para la tabla comparativa y los gráficos)
// c.winners: ganador(es); c.decidedBy: métrica que decidió
```

`formatDecimal(x, '.')` usa punto decimal si la interfaz lo prefiere.

## 2. Métricas (FAQ 5 del enunciado)

| Métrica | Fórmula | Campo |
|---|---|---|
| Retorno | fin − llegada | `ProcessMetrics::turnaroundTime` |
| Espera | retorno − ráfaga | `ProcessMetrics::waitingTime` |
| Respuesta | primera ejecución − llegada | `ProcessMetrics::responseTime` |
| Retorno promedio | Σ retorno ÷ n | `SystemMetrics::avgTurnaroundTime` |
| Espera promedio | Σ espera ÷ n | `SystemMetrics::avgWaitingTime` |
| Uso de CPU | tiempo ocupado ÷ tiempo total × 100 (reloj desde 0) | `SystemMetrics::cpuUtilization` |
| Adicionales | respuesta promedio, cambios de contexto, rendimiento (procesos ÷ tiempo) | `avgResponseTime`, `contextSwitches`, `throughput` |

Los valores se guardan sin redondear y se redondean a dos decimales solo al mostrarlos.

## 3. Criterio del mejor algoritmo

1. **Menor espera promedio.** La ráfaga de cada proceso es fija; lo único que cambia entre algoritmos es cuánto espera en la cola de listos, así que es la métrica que mide directamente la calidad de la planificación.
2. Si empatan: **menor retorno promedio**.
3. Si siguen empatados: **menor respuesta promedio** (interactividad).
4. Si siguen empatados: **menos cambios de contexto** (menos sobrecarga para el sistema operativo).
5. Si todo es igual: **empate**, y la conclusión lo dice.

Dos valores son iguales si coinciden a dos decimales (la precisión con la que se muestran).

## 4. Validación

- `tests/test_metrics.cpp`: 442 comprobaciones. FCFS y SJF con el motor real; Round Robin (q = 2, 4, 6, convención A) y Prioridades (con y sin desalojo) contra **todas** las filas de `docs/round_robin_esperado.csv` y `docs/prioridades_esperado.csv`.
  - Round Robin y Prioridades se prueban con versiones mínimas de referencia dentro del archivo de pruebas, porque `round_robin.cpp` y `priority.cpp` aún no están en `main`. Cuando lleguen, hay que cambiar esas clases por las reales y volver a correr la prueba.
- `docs/validacion_metricas.xlsx`: hoja de Excel con las fórmulas y la comparación contra el simulador. Resultado: **21 de 21 algoritmos y 105 de 105 procesos coinciden**.

| Conjunto | Mejor algoritmo (de los 7 probados) | Espera promedio |
|---|---|---|
| 1 | Prioridades con desalojo | 6,50 |
| 2 | Prioridades con desalojo | 4,80 |
| 3 | SJF | 2,00 |
