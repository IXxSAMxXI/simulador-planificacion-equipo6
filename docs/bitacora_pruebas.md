# Bitácora de pruebas y fallos

**Equipo 6 · Responsable: José Oropeza (Guardián de Pruebas y Archivos)**

Registro de cada corrida de pruebas y de cada fallo encontrado. Un fallo se anota aunque se corrija en el momento.

## 1. Corridas

| Fecha | Plataforma y compilador | Qué se probó | Resultado | Quién |
|---|---|---|---|---|
| 18/12/2026 | Windows 11 x64 · MSVC 19.29 (VS 2019 Build Tools) · `build.bat` con `/W4 /permissive- /utf-8` | Compilación del motor, `Utils/` y pruebas | 0 advertencias, 0 errores | José |
| 18/12/2026 | Ídem | `test_core` (motor, FCFS, SJF) | 90 de 90 correctas | José |
| 18/12/2026 | Ídem | `test_utils`: lectura de `conjunto1-3.txt`, entradas inválidas, guardado, generación manual y aleatoria | 110 de 110 correctas | José |
| 19/12/2026 | Windows 11 x64 · MSVC 19.29 · `build.bat` desde cero (revisión del PR #9) | Compilación de todo `main` (motor, 5 algoritmos, métricas, `Utils/`), 4 pruebas y 2 demos | 0 advertencias, 0 errores; aviso esperado: falta `main.cpp` | José |
| 19/12/2026 | Ídem | `test_core` 90 · `test_utils` 110 · `test_turnos` 351 · `test_metrics` 442 | **993 de 993** correctas | José |
| 19/12/2026 | Ídem | `demo_turnos` | Corre completa, sin errores | José |
| 19/12/2026 | Ídem | Los 8 algoritmos del código real (FCFS, SJF, SRTF, RR q = 2/4/6, Prioridades con y sin desalojo) sobre `conjunto1-3.txt`, cotejados con `docs/round_robin_esperado.md` y `docs/prioridades_esperado.md` | Las 24 corridas coinciden en retorno, espera, respuesta, uso de CPU y cambios de contexto | José |
| 19/12/2026 | Windows 11 x64 · MSVC 19.29 · `build.bat` desde cero | Corrección del fallo 1 y comentarios del motor: 4 pruebas | 0 advertencias; `test_core` 90 · `test_utils` 110 · `test_turnos` 351 · `test_metrics` 447 → **998 de 998** | José |
| 19/12/2026 | Ídem | Exportación de resultados (`Utils/result_exporter`): informe .txt, .csv para Excel y errores | 0 advertencias; `test_utils` 159 → **1047 de 1047** con las otras tres pruebas. Revisado a ojo el informe y el CSV de FCFS, SJF y RR q=4 sobre el Conjunto 1 | José |
| 19/12/2026 | Ídem, con la interfaz de Franco (PR #14) | Compilación completa con `main.cpp` y `UI/` y las 4 pruebas | 0 advertencias; se genera `bin\simulador.exe`; **1047 de 1047** | José |
| 19/12/2026 | Ídem | Prueba integrada del ejecutable (`tools/prueba_integrada.py`): 3 conjuntos con 8 variantes exportadas a CSV y cotejadas con `docs/*_esperado.csv`, archivo con errores, entradas inválidas, traza, exportación, procesos a mano, semilla y fin de entrada | **119 de 119** correctas | José |
| 19/12/2026 | Ídem | Casos 4 a 9 del plan de la Fase 4 a mano (sección 3) | Todos correctos; ver fallo 2 | José |

Pendiente: repetir con MSVC de VS 2026 Build Tools (plataforma de entrega) y con Apple Clang en macOS.

## 2. Fallos encontrados

| # | Fecha | Módulo | Descripción y cómo reproducirlo | Gravedad | Estado | Corrección |
|---|---|---|---|---|---|---|
| 1 | 19/12/2026 | `Core/metrics.cpp` (`formatDecimal`, `toHundredths`) | Algunos promedios k/n que terminan en 5 en la tercera cifra se redondeaban hacia abajo: 23/40 = 0,575 se mostraba «0,57» (Excel: 0,58). Pasa con listas de 40 u 80 procesos (574 casos con n ≤ 100); no con los conjuntos 1-3. Se reproduce con `formatDecimal(23.0 / 40.0)`. | Media | Corregido | Margen relativo de 1e-12 antes de `llround()`; prueba nueva en `test_metrics.cpp` que barre todos los k/n con n ≤ 100 (ver `docs/revision_comentarios.md`). |
| 2 | 19/12/2026 | `UI/results_display.cpp` (`showGanttChart`) | Con los valores extremos que permite el generador (100 procesos, ráfagas de hasta 10 000), la tecla **G** de la comparación imprime el Gantt completo de los 8 algoritmos: unas 280 000 líneas (138 000 solo con Round Robin q = 2). No se cae y tarda 1,2 s, pero en una consola real el desplazamiento dura minutos. Se reproduce: menú 1 → 9 con cantidad 100, ráfaga 1 a 10 000, semilla 7; menú 3 → 2 → G. Con los conjuntos y con rangos normales no pasa. | Baja | Abierto (Franco) | Sugerido: mostrar los primeros tramos y un aviso «… y N tramos más (exporte para ver todo)». |

Gravedad: **Alta** (cierra el programa o da resultados incorrectos), **Media** (mensaje confuso o dato mal validado), **Baja** (presentación).

**Observaciones (no son fallos del simulador):**

- 18-19/12/2026 · Desde un script, `call build.bat` respondía «"build.bat" no se reconoce como un comando…». Causa: la variable de entorno `NoDefaultCurrentDirectoryInExePath=1` de esa terminal hace que `cmd` no busque en la carpeta actual. Solución: llamar `build.bat` con su ruta completa o como `.\build.bat`. En una consola normal no ocurre.
- 19/12/2026 · Con los 8 algoritmos y el Conjunto 1, la conclusión automática informa un **empate** entre SRTF y Prioridades con desalojo (mismas métricas en todo). Es el comportamiento esperado de `chooseBestAlgorithm()`; para la demo conviene comparar con el Conjunto 2, donde hay un ganador claro.

## 3. Plan de pruebas de la Fase 4 (ejecutado el 19/12/2026 con `bin\simulador.exe`)

| # | Caso | Resultado esperado | Resultado |
|---|---|---|---|
| 1 | Cargar `conjunto1.txt`, `conjunto2.txt` y `conjunto3.txt` y ejecutar los 4 algoritmos | Métricas iguales a la hoja de Excel, a dos decimales | ✅ Iguales (8 variantes exportadas desde la interfaz y cotejadas fila por fila) |
| 2 | Round Robin con quantum 2, 4 y 6 en los Conjuntos 1 y 2 | Iguales a Excel | ✅ Iguales, también en el Conjunto 3 |
| 3 | Cargar `ejemplo_con_errores.txt` | Se listan las 7 líneas con error y se ofrece simular con P1, P4 y P7; el programa no se cierra | ✅ Pregunta «¿Desea cargarlos de todos modos? [S/n]» |
| 4 | Cargar un archivo que no existe, uno vacío y uno solo con comentarios | Mensaje claro y vuelta al menú | ✅ «No se pudo abrir el archivo…» y «El archivo no contiene procesos…» |
| 5 | Quantum 0, negativo, con letras o enorme | Se rechaza y se vuelve a pedir | ✅ 0, -3, `abc`, `99999999999` y `2.5` rechazados |
| 6 | Opción de menú con letras, vacía o fuera de rango | Se rechaza y se vuelve a pedir | ✅ «Entrada inválida…» o «Fuera de rango…» |
| 7 | Crear a mano un proceso con ID repetido, ráfaga 0 o llegada negativa | Mensaje de error, la lista no cambia | ✅ Llegada y ráfaga se piden de nuevo; ID repetido: «Ya existe un proceso con el ID…» |
| 8 | Generar 100 procesos aleatorios y simular | Termina, la tabla y el Gantt siguen siendo legibles | ⚠️ Con rangos normales, sí. Con ráfagas de hasta 10 000, el Gantt de **G** es demasiado largo (fallo 2) |
| 9 | Simular sin procesos cargados | Mensaje claro, sin cerrarse | ✅ «Primero cargue o cree procesos (opción 1)» |
| 10 | Ejecutar el paquete final en el equipo de la demostración | Abre, carga los conjuntos y muestra colores y tildes correctamente | ⟦PENDIENTE: en el ensayo⟧ |
