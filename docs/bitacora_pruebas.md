# Bitácora de pruebas y fallos

**Equipo 6 · Responsable: José Oropeza (Guardián de Pruebas y Archivos)**

Registro de cada corrida de pruebas y de cada fallo encontrado. Un fallo se anota aunque se corrija en el momento.

## 1. Corridas

| Fecha | Plataforma y compilador | Qué se probó | Resultado | Quién |
|---|---|---|---|---|
| 18/12/2026 | Windows 11 x64 · MSVC 19.29 (VS 2019 Build Tools) · `build.bat` con `/W4 /permissive- /utf-8` | Compilación del motor, `Utils/` y pruebas | 0 advertencias, 0 errores | José |
| 18/12/2026 | Ídem | `test_core` (motor, FCFS, SJF) | 90 de 90 correctas | José |
| 18/12/2026 | Ídem | `test_utils`: lectura de `conjunto1-3.txt`, entradas inválidas, guardado, generación manual y aleatoria | 110 de 110 correctas | José |

Pendiente: repetir con MSVC de VS 2026 Build Tools (plataforma de entrega) y con Apple Clang en macOS.

## 2. Fallos encontrados

| # | Fecha | Módulo | Descripción y cómo reproducirlo | Gravedad | Estado | Corrección |
|---|---|---|---|---|---|---|
| — | — | — | Sin fallos registrados todavía. | — | — | — |

Gravedad: **Alta** (cierra el programa o da resultados incorrectos), **Media** (mensaje confuso o dato mal validado), **Baja** (presentación).

## 3. Plan de pruebas de la Fase 4 (por ejecutar con el simulador integrado)

| # | Caso | Resultado esperado |
|---|---|---|
| 1 | Cargar `conjunto1.txt`, `conjunto2.txt` y `conjunto3.txt` y ejecutar los 4 algoritmos | Métricas iguales a la hoja de Excel, a dos decimales |
| 2 | Round Robin con quantum 2, 4 y 6 en los Conjuntos 1 y 2 | Iguales a Excel |
| 3 | Cargar `ejemplo_con_errores.txt` | Se listan las 7 líneas con error y se ofrece simular con P1, P4 y P7; el programa no se cierra |
| 4 | Cargar un archivo que no existe, uno vacío y uno solo con comentarios | Mensaje claro y vuelta al menú |
| 5 | Quantum 0, negativo, con letras o enorme | Se rechaza y se vuelve a pedir |
| 6 | Opción de menú con letras, vacía o fuera de rango | Se rechaza y se vuelve a pedir |
| 7 | Crear a mano un proceso con ID repetido, ráfaga 0 o llegada negativa | Mensaje de error, la lista no cambia |
| 8 | Generar 100 procesos aleatorios y simular | Termina, la tabla y el Gantt siguen siendo legibles |
| 9 | Simular sin procesos cargados | Mensaje «No hay procesos para simular» |
| 10 | Ejecutar el paquete final en el equipo de la demostración | Abre, carga los conjuntos y muestra colores y tildes correctamente |
