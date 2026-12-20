# Simulador de Algoritmos de Planificación de CPU · Equipo 6

**Sistemas Operativos · UCAB · Prof. Gustavo Lara Jr. · Equipo 6**
Repositorio del simulador. El motor (`Process`, `Scheduler`, FCFS y SJF no apropiativo) es de la **Arquitecta de Planificación** (Nadibeth Buiz); cada módulo indica su responsable.
Plataforma: Windows 11 x64 (entrega y demostración) · C++17 · VS Code con CMake · MSVC Build Tools en Windows y Apple Clang en macOS.

---

## 1. Qué hay en esta carpeta

```
simulador-planificacion-equipo6/
├── CMakeLists.txt            Proyecto CMake (VS Code en Windows y macOS)
├── build.bat                 Alternativa en Windows sin CMake (MSVC)
├── .gitignore                Excluye ejecutables y carpetas de compilación
├── Core/                     Motor (Arquitecta de Planificación)
│   ├── process.h / .cpp      Clase Process y modelo de estados
│   ├── scheduler.h / .cpp    Clase base Scheduler, Gantt, traza y validación
│   ├── metrics.h / .cpp      Métricas y conclusión del mejor algoritmo (Analista)
│   └── algorithms/
│       ├── fcfs.h / .cpp         First Come, First Served
│       ├── sjf.h / .cpp          Shortest Job First (no apropiativo)
│       ├── round_robin.h / .cpp  Round Robin con quantum configurable (Estratega)
│       ├── priority.h / .cpp     Prioridades con y sin desalojo (Estratega)
│       └── srtf.h / .cpp         SRTF, SJF apropiativo, opcional (Estratega)
├── Utils/                    Guardián de Pruebas y Archivos
│   ├── file_handler.h / .cpp       Lectura y guardado de listas de procesos
│   ├── process_generator.h / .cpp  Creación manual y aleatoria de procesos
│   └── result_exporter.h / .cpp    Exportar resultados a .txt y .csv (Excel)
├── data/                     conjunto1-3.txt y ejemplo_con_errores.txt
├── tests/
│   ├── test_core.cpp         Motor, FCFS y SJF: 90 comprobaciones
│   ├── test_utils.cpp        Archivos, generador y exportación: 159 comprobaciones
│   ├── test_turnos.cpp       Round Robin, Prioridades y SRTF: 351 comprobaciones
│   └── test_metrics.cpp      Métricas y mejor algoritmo: 447 comprobaciones
├── demo/
│   ├── demo_motor.cpp        Demo del hito H1: FCFS y SJF
│   └── demo_turnos.cpp       Demo de Round Robin, Prioridades y SRTF
├── docs/                     Formato de archivos, bitácora, manual, guion de la demo,
│                             métricas (metricas.md), hoja validacion_metricas.xlsx,
│                             borrador de la presentación y resultados esperados de RR y Prioridades
└── tools/                    Scripts en Python: resultados esperados y prueba integrada del simulador
```

### Estado de los módulos

| Módulo | Responsable | Estado |
|---|---|---|
| `Core/process`, `Core/scheduler`, FCFS, SJF, `CMakeLists.txt`, `build.bat` | Nadibeth (Arquitecta) | Listo y probado |
| `Utils/file_handler`, `Utils/process_generator`, `data/`, bitácora | José (Guardián) | Listo y probado |
| `Core/algorithms/round_robin`, `Core/algorithms/priority`, `Core/algorithms/srtf` | Samuel (Estratega) | Listo y probado |
| `Core/metrics`, `docs/metricas.md` y `docs/validacion_metricas.xlsx` | Paola (Analista) | Listo y probado |
| `main.cpp`, `UI/interface`, `UI/results_display` | Franco (Diseñador) | Listo y probado |
| Manual de usuario, presentación y guion de la demo | José y Samuel | Borradores en `docs/`; faltan las capturas y los datos de la interfaz |

**Convenciones acordadas:** en Round Robin, si un proceso llega en el mismo instante en que otro agota su quantum, entra primero el que llega. En Prioridades, el número menor es la prioridad más alta, y hay versión con y sin desalojo. El mejor algoritmo es el de menor espera promedio; si empatan se mira el retorno, luego la respuesta y luego los cambios de contexto.

## 2. Cómo compilar

**En VS Code (Windows y macOS)**
1. Instalar las extensiones **C/C++** y **CMake Tools** de Microsoft.
2. *Archivo > Abrir carpeta…* y elegir la carpeta del repositorio.
3. Cuando CMake Tools pida un kit (o con *CMake: Select a Kit*):
   - **Windows:** el de *Visual Studio Build Tools 2026* para **amd64 (x64)**.
   - **macOS:** el de **Clang** de las Command Line Tools de Xcode.
4. Compilar con **F7** (*CMake: Build*).
5. Elegir el ejecutable con *CMake: Set Launch/Debug Target* (`test_core`, `test_utils`, `test_turnos`, `test_metrics`, `demo_motor`, `demo_turnos` o `simulador`) y correrlo con **Shift+F5**, o depurarlo con **Ctrl+F5**.

**Por terminal**
- **Windows** (*x64 Native Tools Command Prompt for VS 2026*): ejecutar `build`. Los ejecutables quedan en `bin\`.
- **macOS:** `cmake -S . -B build && cmake --build build && (cd build && ctest)` (corre las cuatro pruebas)

**Verificación hecha:** el código compila sin advertencias en modo estricto (`-Wall -Wextra -Wpedantic -Wconversion -Werror`) con GCC y Clang y pasa las pruebas con AddressSanitizer. En Windows, José compiló el motor y `Utils` con MSVC (`/W4 /permissive- /utf-8`): 0 advertencias (ver `docs/bitacora_pruebas.md`). Falta repetirlo con las Build Tools 2026 (MSVC 14.50) que declara el anteproyecto y con Apple Clang en macOS.

**Paquete de entrega:** en la misma consola, `empaquetar` compila todo, corre las cuatro pruebas (si alguna falla, no empaqueta) y arma `dist\SimuladorPlanificacion_Equipo6.zip` con `simulador.exe`, `data\`, el manual y las diapositivas en PDF y un `LEEME.txt`. Necesita `main.cpp`.

**Archivos nuevos:** `build.bat` compila solo todos los `.cpp` de `Core\`, `Core\algorithms\` y `Utils\`. En CMake hay que quitar el `#` de la línea del archivo en `CMakeLists.txt`. El ejecutable final `simulador` se crea solo, en CMake y en `build.bat`, en cuanto exista `main.cpp` en la raíz; toma todos los `.cpp` de `UI/`.

**Repositorio (responsabilidad de la Arquitecta):** nadie trabaja directo en `main`. Cada integrante crea su rama, agrega sus `.cpp` al `CMakeLists.txt` y abre un pull request. **Otro integrante** lo revisa, lo compila en Windows, comprueba que las cuatro pruebas sigan pasando y recién entonces lo une a `main`. Nadie aprueba ni une su propio pull request.

## 3. Resultados verificados

Las cuatro pruebas deben pasar completas: `test_core` (90), `test_utils` (159), `test_turnos` (351) y `test_metrics` (447), **1047 comprobaciones** en total. Con el simulador ya compilado, `python tools/prueba_integrada.py` lo maneja como un usuario y coteja lo que exporta con los valores esperados (119 comprobaciones). Además, los 8 algoritmos (FCFS, SJF, RR con q = 1, 2 y 3, Prioridades con y sin desalojo y SRTF) se compararon contra una implementación de referencia independiente en 6000 listas de procesos aleatorias, sin ninguna diferencia. Los valores esperados de FCFS y SJF se calcularon a mano:

| Conjunto | Algoritmo | Orden de ejecución (Gantt) | Retorno prom. | Espera prom. |
|---|---|---|---|---|
| 1 | FCFS | P1 0-8 · P2 8-12 · P3 12-21 · P4 21-26 | 15,25 | 8,75 |
| 1 | SJF | P1 0-8 · P2 8-12 · P4 12-17 · P3 17-26 | 14,25 | 7,75 |
| 2 | FCFS | P1 0-10 · P2 10-13 · P3 13-19 · P4 19-20 · P5 20-24 | 13,20 | 8,40 |
| 2 | SJF | P1 0-10 · P4 10-11 · P2 11-14 · P5 14-18 · P3 18-24 | 11,40 | 6,60 |
| 3 | FCFS | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P4 11-15 · P5 15-17 · P6 17-19 | 5,33 | 2,67 |
| 3 | SJF | P1 0-3 · P2 3-6 · IDLE 6-9 · P3 9-11 · P5 11-13 · P6 13-15 · P4 15-19 | 4,67 | 2,00 |

En el Conjunto 3 el uso de CPU es 84,21 % (16 de 19 unidades) por el tramo IDLE. Los resultados esperados de Round Robin y Prioridades están en `docs/round_robin_esperado.md` y `docs/prioridades_esperado.md`; las métricas de 7 algoritmos en los 3 conjuntos (21 corridas, 105 procesos) se validan en `docs/validacion_metricas.xlsx` y coinciden todas.

Casos especiales probados: CPU ociosa al inicio y entre procesos, llegadas simultáneas, empates en SJF, un solo proceso, entradas inválidas, volver a simular la misma lista, y algoritmos mal escritos que el motor detecta.

## 4. Cómo funciona el motor

**`Process`** guarda los datos del enunciado (ID, llegada, ráfaga, prioridad, estado) y los que produce la simulación (tiempo restante, primer uso de CPU, fin). Los datos de entrada se validan al crear el objeto y no cambian después.

**Modelo de estados** (enunciado, sección 3.2):

```
Nuevo ──llega──> Listo ──despacho──> Ejecutando ──fin de ráfaga──> Terminado
                   ^                     │
                   └──── desalojo ───────┘   (Round Robin, prioridad apropiativa)
```

Solo el `Scheduler` puede cambiar el estado de un proceso, y cualquier transición inválida, como Terminado a Listo, se rechaza con un error. Cada cambio queda registrado con su instante en la traza (`events`).

**`Scheduler`** es la clase base de los 4 algoritmos (patrón *método plantilla*):

1. `run(lista)` valida la lista (no vacía, IDs únicos, tiempos que caben en un `int`), hace una copia y pone todos los procesos en estado Nuevo. La lista original nunca se modifica.
2. Llama a `schedule()`, que cada algoritmo implementa usando las herramientas protegidas del motor.
3. Revisa que el resultado sea coherente: todos terminados, Gantt continuo y cada proceso con exactamente su ráfaga. Si un algoritmo tiene un error, lo avisa con un mensaje claro en vez de mostrar resultados incorrectos.
4. Devuelve un `ScheduleResult`.

**Convenciones acordadas:**
- El reloj empieza en **0**. Si nadie ha llegado, el Gantt muestra un tramo `IDLE` (CPU ociosa).
- **Llegadas simultáneas:** se atienden en el orden de la lista de entrada (orden del archivo o del registro manual).
- **SJF:** gana la menor ráfaga; si empatan, el que llegó primero; si también llegaron juntos, el primero de la lista.

## 5. Contrato para el resto del equipo

### Lo que devuelve cada simulación: `ScheduleResult`

| Campo | Contenido |
|---|---|
| `algorithm` | Nombre del algoritmo (`"FCFS"`, `"SJF"`…) |
| `processes` | Procesos ya terminados, **en el mismo orden de la entrada** |
| `gantt` | `vector<GanttSlice>`: `processId` (o `"IDLE"`), `start`, `end`, `duration()`, `isIdle()` |
| `events` | Traza de estados: `time`, `processId`, `from`, `to` (`toString()` da el nombre en español) |
| `totalTime` | Instante en que termina el último proceso |
| `busyTime` / `idleTime` | Unidades con la CPU ocupada / ociosa |
| `contextSwitches` | Veces que la CPU pasó de un proceso a otro (métrica adicional opcional) |

De cada `Process`: `id()`, `arrivalTime()`, `burstTime()`, `priority()`, `startTime()` (primer uso de CPU), `finishTime()`, `state()`.

### Samuel · Estratega de Turnos (`round_robin.cpp`, `priority.cpp`)
Heredar de `Scheduler`, implementar `name()`, `isPreemptive()` y `schedule()`, y agregar el `.cpp` al `CMakeLists.txt`. Herramientas disponibles dentro de `schedule()`:

| Herramienta | Qué hace |
|---|---|
| `admitArrivals()` | Pasa a Listo lo que llegó hasta `now()` y lo devuelve en orden de llegada |
| `runProcess(p, u)` | Ejecuta `u` unidades de `p`: lo despacha si estaba Listo, avanza el reloj, registra el Gantt y lo termina si acabó su ráfaga |
| `preempt(p)` | Desaloja al proceso en ejecución (Ejecutando a Listo); luego hay que volver a ponerlo en la cola |
| `idleUntilNextArrival()` | CPU ociosa hasta la próxima llegada (solo si no hay nadie listo) |
| `now()`, `allFinished()`, `hasPendingArrivals()`, `nextArrivalTime()` | Consultas del estado de la simulación |

El motor ya cuenta los cambios de contexto (`contextSwitches`) cada vez que despacha a un proceso distinto, así que el registro de cambios de contexto que asigna el cronograma sale solo, sin código extra en Round Robin. `startTime()` se guarda solo en el **primer** despacho, así el tiempo de respuesta sale bien aunque el proceso se desaloje varias veces. En Round Robin, si un proceso llega en el mismo instante en que otro agota su quantum, llamar a `admitArrivals()` **antes** de reencolar al desalojado deja primero al que llega. Esa es la convención más usada, pero conviene acordarla con Paola para que sus cálculos en Excel coincidan. El motor lanza un error si se intenta ejecutar un proceso sin desalojar al que tiene la CPU, o si la CPU queda ociosa con procesos listos.

### Paola · Analista de Rendimiento (`metrics.cpp`)
Con `ScheduleResult` se calculan las 6 métricas del enunciado:
- **Retorno** = `finishTime() - arrivalTime()`
- **Espera** = retorno - `burstTime()`
- **Respuesta** = `startTime() - arrivalTime()`
- **Uso de CPU** = `busyTime / totalTime × 100`, con el reloj desde 0 (incluye la espera inicial si el primer proceso llega tarde)

### Franco · Diseñador de la Consola (`UI/`)
- `gantt` trae los tramos listos para dibujar, incluidos los `IDLE`.
- `description()` e `isPreemptive()` sirven para el menú de algoritmos.
- `run()` lanza `std::invalid_argument` con un mensaje en español cuando los datos están mal: atraparlo y mostrar `e.what()`.

### Franco · Integración final (`main.cpp`)
- `main.cpp` va en la raíz y contiene solo `main()`: activa UTF-8 y colores en la consola (`#ifdef _WIN32`) y llama al menú de `UI/interface`.
- Con solo crear `main.cpp` y los `.cpp` de `UI/`, CMake y `build.bat` generan `simulador` (`bin\simulador.exe`); no hay que editar los archivos de compilación.
- Para comparar los 4 algoritmos, crear un objeto de cada uno y llamar `run()` con la **misma** lista: el motor trabaja sobre una copia, así que la lista del usuario no cambia entre corridas.

### José · Guardián de Pruebas y Archivos (`Utils/`)
- Crear procesos con `Process(id, llegada, ráfaga, prioridad)`.
- Para avisar errores de una línea del archivo sin excepciones, usar `Process::validate(...)`: devuelve `""` si los datos son válidos o el mensaje del error.
- Los ID no pueden tener espacios, comas ni punto y coma.
- Para el botón *Exportar resultados*: `ResultExporter::save(ruta, resultados, "Conjunto 1")` con las `SystemMetrics` de cada algoritmo. Devuelve `""` o el mensaje de error; el formato sale de la extensión (`.txt` informe, `.csv` Excel). Ver `docs/formato_archivos.md`, sección 4.

## 6. Referencias

- Tanenbaum, A. S. y Bos, H. (2023). *Modern operating systems* (5.ª ed.). Pearson. §2.1.5 (estados de un proceso, p. 92) y §2.5.2 (FCFS y SJF, pp. 160-161).
- Silberschatz, A., Galvin, P. B. y Gagne, G. (2018). *Operating system concepts* (10.ª ed.). Wiley. Cap. 5.
- Lara Jr., G. (2026). *Enunciado del proyecto: Simulador de algoritmos de planificación de CPU con análisis de rendimiento*. UCAB.
