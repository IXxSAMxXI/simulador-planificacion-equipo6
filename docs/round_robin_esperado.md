# Resultados esperados de Round Robin (quantum 2, 4 y 6)

**Equipo 6 · Responsable: José Oropeza (Guardián de Pruebas y Archivos)** · Corte: 18/12/2026

Valores para cotejar con la hoja de Excel de la Analista (punto 16 del plan) y con `round_robin.cpp` cuando exista (criterio de la Fase 2: Round Robin validado con los Conjuntos 1 y 2 para quantum 2, 4 y 6).

- **Cómo se calcularon:** `python tools/round_robin_esperado.py --csv docs/round_robin_esperado.csv`. El script es independiente del código C++ y lee los mismos `data/conjunto1-3.txt`.
- **Verificación manual:** Conjunto 1 con q = 4 y Conjunto 2 con q = 2 (convención A) se recalcularon a mano paso a paso y coinciden.
- **Detalle por proceso para Excel:** [`round_robin_esperado.csv`](round_robin_esperado.csv) (separador `;`, se abre directo en Excel en español).

## 1. Convenciones usadas

Las mismas del motor (README y `Core/scheduler.h`):

- El reloj empieza en 0 y el tiempo es entero.
- Llegadas simultáneas: en el orden del archivo.
- Si un proceso agota su quantum y no hay nadie más en la cola, sigue en la CPU.
- Cambio de contexto: cada vez que la CPU pasa a un proceso distinto del último que la usó. La CPU ociosa no cuenta, y el primer despacho tampoco.
- Uso de CPU = tiempo ocupado ÷ tiempo total × 100, con el reloj desde 0.

### ⚠ Decisión pendiente que cambia los resultados (punto 18 del plan)

Cuando un proceso **llega en el mismo instante** en que otro **agota su quantum**, ¿quién va primero en la cola?

- **Convención A (propuesta del README):** primero el que llega y después el desalojado. En el motor: llamar a `admitArrivals()` antes de reencolar al desalojado.
- **Convención B:** primero el desalojado y después el que llega.

En el **Conjunto 3** da lo mismo, pero en los **Conjuntos 1 y 2 sí cambia los promedios**. Por eso Samuel, Paola y el resto del equipo tienen que elegir una antes de comparar con Excel. Abajo están las dos versiones donde difieren; donde no, se indica «A = B».

## 2. Resultados

### Conjunto 1 · P1 (0, 8) · P2 (1, 4) · P3 (2, 9) · P4 (3, 5)

| q | Conv. | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|---|
| 2 | A | P1 0-2 · P2 2-4 · P3 4-6 · P1 6-8 · P4 8-10 · P2 10-12 · P3 12-14 · P1 14-16 · P4 16-18 · P3 18-20 · P1 20-22 · P4 22-23 · P3 23-26 | **19,25** | **12,75** | **2,00** | 100,00 % | 12 |
| 2 | B | P1 0-2 · P2 2-4 · P1 4-6 · P3 6-8 · P4 8-10 · P2 10-12 · P1 12-14 · P3 14-16 · P4 16-18 · P1 18-20 · P3 20-22 · P4 22-23 · P3 23-26 | **18,75** | **12,25** | **2,50** | 100,00 % | 12 |
| 4 | A = B | P1 0-4 · P2 4-8 · P3 8-12 · P4 12-16 · P1 16-20 · P3 20-24 · P4 24-25 · P3 25-26 | **18,25** | **11,75** | **4,50** | 100,00 % | 7 |
| 6 | A = B | P1 0-6 · P2 6-10 · P3 10-16 · P4 16-21 · P1 21-23 · P3 23-26 | **18,50** | **12,00** | **6,50** | 100,00 % | 5 |

Por proceso (retorno / espera / respuesta):
- q = 2 (A): P1 22/14/0 · P2 11/7/1 · P3 24/15/2 · P4 20/15/5
- q = 2 (B): P1 20/12/0 · P2 11/7/1 · P3 24/15/4 · P4 20/15/5
- q = 4: P1 20/12/0 · P2 7/3/3 · P3 24/15/6 · P4 22/17/9
- q = 6: P1 23/15/0 · P2 9/5/5 · P3 24/15/8 · P4 18/13/13

### Conjunto 2 · P1 (0, 10) · P2 (2, 3) · P3 (4, 6) · P4 (6, 1) · P5 (8, 4)

| q | Conv. | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|---|
| 2 | A | P1 0-2 · P2 2-4 · P1 4-6 · P3 6-8 · P2 8-9 · P4 9-10 · P1 10-12 · P5 12-14 · P3 14-16 · P1 16-18 · P5 18-20 · P3 20-22 · P1 22-24 | **13,00** | **8,20** | **1,80** | 100,00 % | 12 |
| 2 | B | P1 0-4 · P2 4-6 · P1 6-8 · P3 8-10 · P2 10-11 · P4 11-12 · P1 12-14 · P5 14-16 · P3 16-18 · P1 18-20 · P5 20-22 · P3 22-24 | **13,80** | **9,00** | **3,40** | 100,00 % | 11 |
| 4 | A | P1 0-4 · P2 4-7 · P3 7-11 · P1 11-15 · P4 15-16 · P5 16-20 · P3 20-22 · P1 22-24 | **13,80** | **9,00** | **4,40** | 100,00 % | 7 |
| 4 | B | P1 0-4 · P2 4-7 · P1 7-11 · P3 11-15 · P4 15-16 · P5 16-20 · P1 20-22 · P3 22-24 | **13,80** | **9,00** | **5,20** | 100,00 % | 7 |
| 6 | A | P1 0-6 · P2 6-9 · P3 9-15 · P4 15-16 · P1 16-20 · P5 20-24 | **12,80** | **8,00** | **6,00** | 100,00 % | 5 |
| 6 | B | P1 0-6 · P2 6-9 · P3 9-15 · P1 15-19 · P4 19-20 · P5 20-24 | **13,40** | **8,60** | **6,80** | 100,00 % | 5 |

Por proceso (retorno / espera / respuesta):
- q = 2 (A): P1 24/14/0 · P2 7/4/0 · P3 18/12/2 · P4 4/3/3 · P5 12/8/4
- q = 2 (B): P1 20/10/0 · P2 9/6/2 · P3 20/14/4 · P4 6/5/5 · P5 14/10/6
- q = 4 (A): P1 24/14/0 · P2 5/2/2 · P3 18/12/3 · P4 10/9/9 · P5 12/8/8
- q = 4 (B): P1 22/12/0 · P2 5/2/2 · P3 20/14/7 · P4 10/9/9 · P5 12/8/8
- q = 6 (A): P1 20/10/0 · P2 7/4/4 · P3 11/5/5 · P4 10/9/9 · P5 16/12/12
- q = 6 (B): P1 19/9/0 · P2 7/4/4 · P3 11/5/5 · P4 14/13/13 · P5 16/12/12

Nota: con q = 4, A y B dan los mismos promedios de retorno y espera, pero distinto Gantt y distinta respuesta promedio.

### Conjunto 3 · P1 (0, 3) · P2 (0, 3) · P3 (9, 2) · P4 (9, 4) · P5 (10, 2) · P6 (11, 2)

| q | Conv. | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|---|
| 2 | A = B | P1 0-2 · P2 2-4 · P1 4-5 · P2 5-6 · IDLE 6-9 · P3 9-11 · P4 11-13 · P5 13-15 · P6 15-17 · P4 17-19 | **5,67** | **3,00** | **1,83** | 84,21 % | 8 |
| 4 | A = B | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P4 11-15 · P5 15-17 · P6 17-19 | **5,33** | **2,67** | **2,67** | 84,21 % | 5 |
| 6 | A = B | igual que q = 4 | **5,33** | **2,67** | **2,67** | 84,21 % | 5 |

Por proceso (retorno / espera / respuesta):
- q = 2: P1 5/2/0 · P2 6/3/2 · P3 2/0/0 · P4 10/6/2 · P5 5/3/3 · P6 6/4/4
- q = 4 y 6: P1 3/0/0 · P2 6/3/3 · P3 2/0/0 · P4 6/2/2 · P5 7/5/5 · P6 8/6/6

Con q ≥ 4 ninguna ráfaga del Conjunto 3 supera el quantum y Round Robin se comporta igual que FCFS (mismos valores que en `docs/formato_archivos.md`). Es un buen ejemplo para el manual y la presentación.

## 3. Qué hacer con estos valores

1. **Equipo:** elegir la convención A o B (recomendación: A, la del README y la más usada en los libros de texto).
2. **Paola:** cargar en Excel la columna de la convención elegida desde el CSV y confirmar que su hoja da lo mismo.
3. **Samuel:** al terminar `round_robin.cpp`, comparar con la tabla. Cuando coincida, José agrega estos casos a `tests/test_utils.cpp`.
4. Lo mismo queda pendiente para **Prioridades**, cuando se decidan la modalidad y la convención numérica.
