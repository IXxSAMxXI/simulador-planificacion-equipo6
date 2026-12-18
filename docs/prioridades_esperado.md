# Resultados esperados de Prioridades (con y sin desalojo)

**Equipo 6 · Responsable: José Oropeza (Guardián de Pruebas y Archivos)** · Corte: 18/12/2026

Valores para cotejar con la hoja de Excel de la Analista (punto 16 del plan) y con `priority.cpp` cuando exista. También sirven para que el equipo tome la decisión pendiente del punto 3 del plan (modalidad y convención numérica) viendo cómo cambian los resultados.

- **Cómo se calcularon:** `python tools/prioridades_esperado.py --csv docs/prioridades_esperado.csv` (con `--mayor` se invierte la convención). El script es independiente del código C++ y lee los mismos `data/conjunto1-3.txt`.
- **Verificación manual:** Conjunto 2 con desalojo y Conjunto 3 sin desalojo se recalcularon a mano paso a paso y coinciden.
- **Detalle por proceso para Excel:** [`prioridades_esperado.csv`](prioridades_esperado.csv) (separador `;`), con la convención «número menor = prioridad más alta».

## 1. Convenciones usadas

- Reloj desde 0, tiempo entero; llegadas simultáneas en el orden del archivo (igual que el motor).
- **El número menor es la prioridad más alta** (la que ya usan los archivos de `data/`). La sección 4 resume qué pasa con la convención contraria.
- **Desempate:** a igual prioridad, el que llegó primero; si llegaron juntos, el primero del archivo. Es la misma regla que usa SJF en el motor.
- **Sin desalojo:** el proceso elegido usa la CPU hasta terminar.
- **Con desalojo:** si llega un proceso de prioridad **estrictamente** más alta, desaloja al que está ejecutando. Un empate de prioridad **no** desaloja. El desalojado vuelve a competir con su prioridad y su llegada originales.
- Cambio de contexto: cada vez que la CPU pasa a un proceso distinto del último que la usó (la CPU ociosa y el primer despacho no cuentan).

## 2. Decisiones pendientes (punto 3 del plan)

1. **¿Con o sin desalojo?** El enunciado admite ambas. Con desalojo, en los Conjuntos 1 y 2 baja el retorno promedio (de 14,25 a 13,00 y de 11,80 a 9,60) y se ven desalojos en el Gantt, lo que luce más en la demo. Sin desalojo es más simple de implementar.
2. **¿El número menor es la prioridad más alta?** Es la convención de los libros de texto (Silberschatz) y la de nuestros archivos. Si se elige la contraria, cambian todos los resultados (sección 4).
3. **¿Un empate de prioridad desaloja?** Aquí se supuso que no, para evitar cambios de contexto innecesarios.

Recomendación: **con desalojo, número menor = más alta y sin desalojo en empates.**

## 3. Resultados (número menor = prioridad más alta)

### Conjunto 1 · P1 (0, 8, **3**) · P2 (1, 4, **1**) · P3 (2, 9, **4**) · P4 (3, 5, **2**)

| Modalidad | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|
| Sin desalojo | P1 0-8 · P2 8-12 · P4 12-17 · P3 17-26 | **14,25** | **7,75** | **7,75** | 100,00 % | 3 |
| Con desalojo | P1 0-1 · P2 1-5 · P4 5-10 · P1 10-17 · P3 17-26 | **13,00** | **6,50** | **4,25** | 100,00 % | 4 |

Por proceso (retorno / espera / respuesta):
- Sin desalojo: P1 8/0/0 · P2 11/7/7 · P3 24/15/15 · P4 14/9/9
- Con desalojo: P1 17/9/0 · P2 4/0/0 · P3 24/15/15 · P4 7/2/2

Nota: sin desalojo, el orden coincide con el de SJF (P1, P2, P4, P3) y da los mismos promedios. Es casualidad de este conjunto: las prioridades siguen el mismo orden que las ráfagas.

### Conjunto 2 · P1 (0, 10, **2**) · P2 (2, 3, **1**) · P3 (4, 6, **3**) · P4 (6, 1, **1**) · P5 (8, 4, **2**)

| Modalidad | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|
| Sin desalojo | P1 0-10 · P2 10-13 · P4 13-14 · P5 14-18 · P3 18-24 | **11,80** | **7,00** | **7,00** | 100,00 % | 4 |
| Con desalojo | P1 0-2 · P2 2-5 · P1 5-6 · P4 6-7 · P1 7-14 · P5 14-18 · P3 18-24 | **9,60** | **4,80** | **4,00** | 100,00 % | 6 |

Por proceso (retorno / espera / respuesta):
- Sin desalojo: P1 10/0/0 · P2 11/8/8 · P3 20/14/14 · P4 8/7/7 · P5 10/6/6
- Con desalojo: P1 14/4/0 · P2 3/0/0 · P3 20/14/14 · P4 1/0/0 · P5 10/6/6

Con desalojo, en t = 8 llega P5 con la misma prioridad que P1 (2): por la regla de empate, **P1 no se desaloja**.

### Conjunto 3 · P1 (0, 3, **2**) · P2 (0, 3, **1**) · P3 (9, 2, **3**) · P4 (9, 4, **1**) · P5 (10, 2, **2**) · P6 (11, 2, **0**)

| Modalidad | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU | Cambios |
|---|---|---|---|---|---|---|
| Sin desalojo | P2 0-3 · P1 3-6 · IDLE 6-9 · P4 9-13 · P6 13-15 · P5 15-17 · P3 17-19 | **5,67** | **3,00** | **3,00** | 84,21 % | 5 |
| Con desalojo | P2 0-3 · P1 3-6 · IDLE 6-9 · P4 9-11 · P6 11-13 · P4 13-15 · P5 15-17 · P3 17-19 | **5,67** | **3,00** | **2,67** | 84,21 % | 6 |

Por proceso (retorno / espera / respuesta):
- Sin desalojo: P1 6/3/3 · P2 3/0/0 · P3 10/8/8 · P4 4/0/0 · P5 7/5/5 · P6 4/2/2
- Con desalojo: P1 6/3/3 · P2 3/0/0 · P3 10/8/8 · P4 6/2/0 · P5 7/5/5 · P6 2/0/0

En t = 0, P2 va antes que P1 aunque está segundo en el archivo, porque tiene más prioridad. En t = 11 llega P6 con prioridad 0 y desaloja a P4.

## 4. Si se elige la convención contraria (número mayor = más alta)

Solo los promedios, para comparar. El detalle sale con `python tools/prioridades_esperado.py --mayor`.

| Conjunto | Modalidad | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---|---|---|---|---|---|
| 1 | Sin desalojo | P1 0-8 · P3 8-17 · P4 17-22 · P2 22-26 | 16,75 | 10,25 | 10,25 | 3 |
| 1 | Con desalojo | P1 0-2 · P3 2-11 · P1 11-17 · P4 17-22 · P2 22-26 | 17,50 | 11,00 | 8,75 | 4 |
| 2 | Sin desalojo | P1 0-10 · P3 10-16 · P5 16-20 · P2 20-23 · P4 23-24 | 14,60 | 9,80 | 9,80 | 4 |
| 2 | Con desalojo | P1 0-4 · P3 4-10 · P1 10-16 · P5 16-20 · P2 20-23 · P4 23-24 | 14,60 | 9,80 | 8,60 | 5 |
| 3 | Ambas | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P5 11-13 · P4 13-17 · P6 17-19 | 5,00 | 2,33 | 2,33 | 5 |

Con esta convención, los procesos largos de los Conjuntos 1 y 2 tienen las prioridades más altas, así que los promedios empeoran.

## 5. Qué hacer con estos valores

1. **Equipo:** decidir los tres puntos de la sección 2.
2. **Samuel:** implementar `priority.cpp` con lo decidido y comparar con la tabla correspondiente.
3. **Paola:** cargar en Excel las filas de la modalidad elegida desde el CSV.
4. **José:** cuando `priority.cpp` coincida, agregar estos casos a `tests/test_utils.cpp`.
