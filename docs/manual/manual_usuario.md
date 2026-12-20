# Manual de usuario · Simulador de Algoritmos de Planificación de CPU

**Universidad Católica Andrés Bello · Facultad de Ingeniería · Sistemas Operativos**
**Profesor:** Gustavo Lara Jr. · **Equipo 6:** Franco Luca Medina, José Oropeza, Nadibeth Buiz, Paola Zambrano y Samuel Parra
**Versión:** borrador 0.3 (19/12/2026) · **Redacción:** José Oropeza (Guardián de Pruebas y Archivos) y Samuel Parra (Estratega de Turnos)

> **Notas del borrador (se eliminan en la versión final).**
> - La sección 4 ya describe la interfaz real de Franco (`UI/`, en `main` desde el 19/12/2026) y se comprobó con el ejecutable.
> - Las capturas las toma Franco (punto 25 del plan); cada lugar está marcado con ⟦CAPTURA⟧.
> - Extensión objetivo: 6 a 8 páginas en PDF (rango «Excelente» de la rúbrica).

---

## 1. Introducción

### 1.1 ¿Qué es el simulador?

El simulador muestra cómo un sistema operativo decide qué proceso usa la CPU en cada instante. El usuario define una lista de procesos, elige un algoritmo de planificación y el programa:

1. ejecuta la simulación unidad de tiempo por unidad de tiempo,
2. dibuja el **diagrama de Gantt** en la consola, incluidos los tramos en que la CPU está ociosa (`IDLE`),
3. calcula las **métricas de rendimiento** de cada proceso y del sistema, y
4. compara varios algoritmos sobre la misma lista y recomienda el mejor.

### 1.2 Algoritmos disponibles

| Algoritmo | Tipo | Idea |
|---|---|---|
| **FCFS** (First Come, First Served) | No apropiativo | Atiende a los procesos en el orden en que llegan. |
| **SJF** (Shortest Job First) | No apropiativo | Entre los procesos listos, elige el de ráfaga más corta. |
| **Round Robin** | Apropiativo | Cada proceso usa la CPU como máximo un *quantum* y vuelve al final de la cola. |
| **Prioridades** | No apropiativo o apropiativo | Elige el proceso listo de mayor prioridad (**número menor = prioridad más alta**, con `0` como máxima). |
| **SRTF** *(opcional)* | Apropiativo | Versión apropiativa de SJF: siempre ejecuta el proceso listo con menor tiempo restante. |

Reglas y convenciones comunes:
- **Llegadas simultáneas:** se atienden en el orden de la lista (el orden del archivo o en que se crearon).
- **Empates en SJF, Prioridades y SRTF:** gana el que llegó primero; si también llegaron juntos, el primero de la lista. En los modos apropiativos (Prioridades y SRTF), un empate **no** desaloja al proceso en ejecución; solo desaloja un criterio estrictamente mejor.
- **Round Robin (convención A):** si un proceso llega en el mismo instante en que otro agota su *quantum*, el recién llegado entra a la cola **antes** que el desalojado. Si al agotarse el *quantum* no hay nadie más esperando, el proceso continúa en la CPU sin desalojo.

### 1.3 Métricas que calcula

| Métrica | Fórmula |
|---|---|
| Tiempo de retorno (por proceso) | fin − llegada |
| Tiempo de espera (por proceso) | retorno − ráfaga |
| Tiempo de respuesta (por proceso) | primera vez en la CPU − llegada |
| Retorno promedio | suma de los retornos ÷ cantidad de procesos |
| Espera promedio | suma de las esperas ÷ cantidad de procesos |
| Uso de CPU | tiempo con la CPU ocupada ÷ tiempo total × 100 |

Todos los valores se muestran con **dos decimales**. El tiempo total se cuenta desde t = 0, así que si el primer proceso llega tarde, esa espera inicial reduce el uso de CPU. También se informa la cantidad de **cambios de contexto**.

---

## 2. Requisitos

| | Windows (plataforma de la demostración) | macOS |
|---|---|---|
| Sistema | Windows 10 u 11 de 64 bits | macOS 12 o posterior |
| Compilador | Build Tools para Visual Studio (MSVC x64), carga de trabajo «Desarrollo para el escritorio con C++» | Command Line Tools de Xcode (Apple Clang) |
| Herramientas | CMake 3.20 o superior (viene con las Build Tools) y, opcionalmente, VS Code con las extensiones **C/C++** y **CMake Tools** | CMake 3.20 o superior |
| Espacio | Unos 3 GB para las Build Tools; el simulador ocupa menos de 5 MB | Unos 2 GB para las Command Line Tools |

Si solo se va a **usar** el ejecutable del paquete de entrega, no hace falta instalar nada de lo anterior (ver la sección 3.1).

---

## 3. Instalación paso a paso

### 3.1 Opción A: usar el paquete ya compilado (Windows)

1. Descomprimir `SimuladorPlanificacion_Equipo6.zip` en una carpeta, por ejemplo `C:\Simulador`.
2. Abrir la carpeta. Debe contener `simulador.exe`, la carpeta `data\` con los archivos de ejemplo, este manual, las diapositivas y un `LEEME.txt` con instrucciones cortas.
3. Hacer doble clic en el ejecutable, o abrir una terminal en esa carpeta y escribir `simulador.exe`.
4. Si Windows muestra «Windows protegió su PC», pulsar **Más información** y luego **Ejecutar de todas formas** (el programa no está firmado digitalmente).

⟦CAPTURA: carpeta del paquete descomprimida⟧

### 3.2 Opción B: compilar en Windows con `build.bat`

1. Instalar las **Build Tools para Visual Studio** desde el sitio de Microsoft y marcar la carga de trabajo **Desarrollo para el escritorio con C++**.
2. Descargar el código del repositorio (botón **Code → Download ZIP** en GitHub, o `git clone`).
3. Abrir el menú Inicio y ejecutar **x64 Native Tools Command Prompt for VS**. Es importante usar esta consola: la consola normal no encuentra el compilador.
4. Entrar a la carpeta del proyecto, por ejemplo `cd C:\Users\<usuario>\Documentos\simulador-planificacion-equipo6`.
5. Escribir `build` y pulsar Enter. Al final debe aparecer **«Listo»**.
6. Los programas quedan en la carpeta `bin\`. Para comprobar la instalación, ejecutar `bin\test_core.exe` y `bin\test_utils.exe`: ambos deben terminar con «Todas las pruebas pasaron».

⟦CAPTURA: consola con la compilación terminada⟧

### 3.3 Opción C: compilar con VS Code y CMake (Windows o macOS)

1. Instalar VS Code y las extensiones **C/C++** y **CMake Tools** de Microsoft.
2. *Archivo → Abrir carpeta…* y elegir la carpeta del proyecto.
3. Cuando CMake Tools pida un *kit*, elegir el de **Visual Studio Build Tools … amd64** en Windows o **Clang** en macOS.
4. Compilar con **F7**.
5. Elegir el programa con *CMake: Set Launch/Debug Target* y ejecutarlo con **Shift+F5**.

En macOS también se puede compilar desde la Terminal:

```
cmake -S . -B build
cmake --build build
./build/simulador
```

⟦CAPTURA: VS Code con el kit elegido⟧

---

## 4. Guía de uso

### 4.1 Menú principal

Al iniciar, el programa muestra el **Panel de Control**. Arriba aparece el **estado actual**: cuántos procesos hay cargados y de dónde vienen, el quantum de Round Robin, el modo de Prioridades y si los colores están activos. Debajo está el menú:

| Opción | Para qué sirve |
|---|---|
| `1` Gestionar procesos | Cargar un conjunto o un archivo, crear, editar, eliminar, generar al azar, guardar o vaciar la lista (4.2). |
| `2` Ejecutar un algoritmo | Simular un algoritmo y ver su Gantt, su tabla y sus métricas (4.3 y 4.4). |
| `3` Comparar algoritmos | Correr varios algoritmos con la misma lista y ver la tabla, los gráficos y la conclusión (4.5). |
| `4` Configurar parámetros | Quantum por defecto, modo de Prioridades y colores (4.6). |
| `5` Exportar últimos resultados | Guardar la última simulación o comparación en `.txt` o `.csv` (4.7). |
| `6` Ayuda | Fórmulas de las métricas, criterio del mejor algoritmo, convenciones y formato de archivos. |
| `0` Salir | Cierra el programa. |

Se elige una opción escribiendo su número y pulsando Enter. Si se escribe algo que no es una opción válida (letras, decimales, un número fuera de rango o nada), el programa avisa y vuelve a preguntar: **nunca se cierra por un dato mal escrito**. Después de cada acción pide *«Pulse Enter para continuar…»*.

⟦CAPTURA: menú principal⟧

### 4.2 Gestionar procesos (opción 1)

La pantalla muestra la lista actual en una tabla (ID, llegada, ráfaga, prioridad y la suma de ráfagas) y estas opciones:

- **`1` a `3`: Cargar Conjunto 1, 2 o 3.** Son los archivos de la carpeta `data`. El programa los busca solo, aunque se ejecute desde `bin\`.
- **`4`: Cargar el ejemplo con errores.** Muestra cómo avisa el programa: indica cada línea con error y su motivo, dice cuántos procesos válidos leyó y pregunta *«¿Desea cargarlos de todos modos? [S/n]»*. Si se responde `N`, se mantiene la lista anterior.
- **`5`: Cargar un archivo propio.** Se escribe la ruta, por ejemplo `data\mi_lista.txt` o `C:\Simulador\data\conjunto1.txt`. El formato se explica en la sección 5.
- **`6`: Agregar un proceso a mano.** Pide el ID (si se pulsa Enter, usa el siguiente libre: P1, P2…), la llegada, la ráfaga y la prioridad (Enter = 0). Rechaza un ID repetido, una ráfaga de 0 o un tiempo negativo sin borrar lo que ya se cargó.
- **`7`: Editar un proceso.** Se escribe su ID y luego los datos nuevos; Enter deja el valor que tenía.
- **`8`: Eliminar un proceso** por su ID.
- **`9`: Generar procesos al azar.** Pide la cantidad (1 a 100), los rangos de llegada, ráfaga y prioridad, si el primero debe llegar en t = 0 y una **semilla** opcional. Con la misma semilla y los mismos rangos sale otra vez la misma lista, lo que sirve para repetir un ejemplo. La semilla usada queda a la vista en el estado actual, por ejemplo «Aleatorio (semilla 123)».
- **`10`: Guardar la lista** en un archivo de texto con el mismo formato que se lee, por ejemplo para conservar una lista generada al azar.
- **`11`: Vaciar la lista** (pide confirmación).

⟦CAPTURA: carga del Conjunto 1⟧
⟦CAPTURA: ejemplo con errores y mensajes por línea⟧

### 4.3 Ejecutar un algoritmo (opción 2)

Se elige uno de los seis:

| Opción | Algoritmo |
|---|---|
| `1` | FCFS: primero en llegar, primero en ser atendido. |
| `2` | SJF: trabajo más corto primero (no apropiativo). |
| `3` | Round Robin: pide el *quantum*, un entero mayor que 0. Si se pulsa Enter usa el actual (`2` al iniciar); los valores típicos son `2`, `4` y `6`. El quantum elegido queda como nuevo valor por defecto. |
| `4` | Prioridades con desalojo (apropiativo). |
| `5` | Prioridades sin desalojo (no apropiativo). |
| `6` | SRTF: menor tiempo restante primero (opcional). |

En Prioridades, **un número menor es una prioridad más alta** (`0` es la máxima). En el modo con desalojo, un proceso solo desaloja al que está en la CPU si su prioridad es **estrictamente** más alta; con la misma prioridad no hay desalojo.

### 4.4 Leer los resultados

Al ejecutar, el programa muestra:

1. **Diagrama de Gantt** en bloques: cada bloque es un proceso con sus instantes de inicio y fin debajo; `IDLE` indica CPU ociosa.
2. **Tabla por proceso:** llegada, ráfaga, prioridad, inicio, fin, retorno, espera y respuesta.
3. **Métricas del sistema:** retorno, espera y respuesta promedio, uso de CPU, tiempo ocioso, cambios de contexto y rendimiento.

Al pie aparecen tres acciones: **`T`** muestra la **traza de estados** de cada proceso (Nuevo → Listo → Ejecutando → Terminado, con el instante de cada cambio); **`E`** exporta el resultado (4.7); **Enter** vuelve al menú de algoritmos.

⟦CAPTURA: Gantt y tabla de FCFS con el Conjunto 1⟧

### 4.5 Comparar algoritmos (opción 3)

Ejecuta varios algoritmos con la **misma lista** y muestra una **tabla comparativa** ordenada de mejor a peor (el ganador se marca con ★), **gráficos de barras** de espera, retorno, respuesta y cambios de contexto, y la **conclusión automática**. Hay tres modos:

- **`1` Los 4 algoritmos obligatorios:** FCFS, SJF, Round Robin con el quantum actual y Prioridades en el modo actual (al iniciar: q = 2 y con desalojo).
- **`2` Comparación completa, 8 variantes:** FCFS, SJF, Round Robin con q = 2, 4 y 6, Prioridades sin y con desalojo, y SRTF.
- **`3` Personalizada:** se responde S/N para cada algoritmo y se pueden escribir varios quantums separados por coma (por ejemplo `2,4,6`). Hay que elegir al menos dos.

Al pie: **`G`** muestra el diagrama de Gantt de cada algoritmo, **`E`** exporta la comparación y **Enter** vuelve.

**Cómo se elige el mejor algoritmo:** gana el de **menor espera promedio**. Si dos empatan, gana el de menor retorno promedio; si siguen empatados, el de menor respuesta promedio y, por último, el de menos cambios de contexto. Si empatan en todo, la conclusión informa el empate (por ejemplo, en el Conjunto 1 SRTF y Prioridades con desalojo dan exactamente los mismos valores).

Ejemplo con el Conjunto 2: con los 4 obligatorios gana **Prioridades con desalojo**, con espera promedio **4,80** (SJF queda segundo con 6,60). En la comparación de 8 variantes gana **SRTF** con **4,00**.

⟦CAPTURA: tabla comparativa y gráfico de barras⟧

### 4.6 Configurar parámetros (opción 4)

- **`1`: Quantum por defecto** de Round Robin, el que usan la opción 2 y los 4 obligatorios de la comparación.
- **`2`: Modo por defecto de Prioridades**, con o sin desalojo, para los 4 obligatorios de la comparación.
- **`3`: Activar o desactivar los colores.** Sirve si la consola muestra códigos raros como `[32m`.

### 4.7 Exportar los resultados (opción 5 o tecla `E`)

Guarda la última simulación o comparación. Se escribe el nombre del archivo y la extensión decide el formato:

- **`.txt`:** informe legible con la tabla de cada algoritmo, sus métricas y, si hay varios, la comparación y la conclusión.
- **`.csv`:** se abre con doble clic en Excel (en español), con una fila por proceso y un resumen por algoritmo con su posición.

Ejemplo: `resultados_conjunto2.csv` queda en la carpeta desde la que se abrió el programa. Si la extensión no es `.txt` ni `.csv`, o la carpeta no existe, el programa lo avisa y no guarda nada.


---

## 5. Archivos de procesos

Un archivo de procesos es un archivo de texto (se puede crear con el Bloc de notas) con **un proceso por línea**:

```
ID  llegada  ráfaga  prioridad
```

- **ID:** nombre único, sin espacios, comas ni punto y coma (por ejemplo `P1`).
- **llegada:** número entero mayor o igual a 0.
- **ráfaga:** número entero mayor que 0.
- **prioridad:** número entero mayor o igual a 0. Es **opcional**: si se omite vale 0.
- Los datos se separan con espacios, tabuladores, comas o punto y coma.
- Las líneas que empiezan con `#` son comentarios y las líneas vacías se ignoran.

Ejemplo (`data\conjunto1.txt`):

```
# ID   Llegada  Ráfaga  Prioridad
P1     0        8       3
P2     1        4       1
P3     2        9       4
P4     3        5       2
```

Archivos incluidos en la carpeta `data`:

| Archivo | Contenido |
|---|---|
| `conjunto1.txt` | Conjunto 1 del enunciado (4 procesos). |
| `conjunto2.txt` | Conjunto 2 del enunciado (5 procesos). |
| `conjunto3.txt` | Conjunto propio del equipo (6 procesos): CPU ociosa, llegadas simultáneas y empates. |
| `ejemplo_con_errores.txt` | 3 líneas válidas y 7 con errores, para ver cómo avisa el programa. |

---

## 6. Ejemplos prácticos

### 6.1 Conjunto 1 con FCFS

Diagrama de Gantt:

```
| P1       | P2   | P3        | P4    |
0          8      12          21      26
```

| Proceso | Llegada | Ráfaga | Inicio | Fin | Retorno | Espera | Respuesta |
|---|---|---|---|---|---|---|---|
| P1 | 0 | 8 | 0 | 8 | 8 | 0 | 0 |
| P2 | 1 | 4 | 8 | 12 | 11 | 7 | 7 |
| P3 | 2 | 9 | 12 | 21 | 19 | 10 | 10 |
| P4 | 3 | 5 | 21 | 26 | 23 | 18 | 18 |

Retorno promedio **15,25** · Espera promedio **8,75** · Uso de CPU **100,00 %**

### 6.2 El mismo conjunto con SJF

Cuando P1 termina en t = 8, ya llegaron P2 (ráfaga 4), P3 (9) y P4 (5). SJF elige primero la ráfaga más corta, así que el orden es P1, P2, **P4**, P3:

```
| P1       | P2   | P4    | P3        |
0          8      12      17          26
```

Retorno promedio **14,25** · Espera promedio **7,75**. SJF baja la espera promedio en 1 unidad: P4 pasa de esperar 18 a 9 porque ya no queda detrás de P3, que es más largo, y P3 solo espera 5 unidades más (de 10 a 15).

### 6.3 CPU ociosa y empates (Conjunto 3 con SJF)

```
| P1  | P2  | IDLE | P3 | P5 | P6 | P4    |
0     3     6      9    11   13   15      19
```

- En t = 0 llegan P1 y P2 con ráfaga 3: empate, gana P1 por estar primero en el archivo.
- Entre t = 6 y t = 9 nadie ha llegado: la CPU queda ociosa (`IDLE`).
- En t = 11, P5 y P6 tienen ráfaga 2: gana P5 por haber llegado antes.

Retorno promedio **4,67** · Espera promedio **2,00** · Uso de CPU **84,21 %** (16 unidades ocupadas de 19).

### 6.4 Round Robin, Prioridades y SRTF

#### Round Robin con el Conjunto 1 (`q = 2`, `4` y `6`, convención A)

| Quantum | Diagrama de Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---|---|---|---|---|
| `q = 2` | `P1[0-2] P2[2-4] P3[4-6] P1[6-8] P4[8-10] P2[10-12] P3[12-14] P1[14-16] P4[16-18] P3[18-20] P1[20-22] P4[22-23] P3[23-26]` | **19,25** | **12,75** | **2,00** | 12 |
| `q = 4` | `P1[0-4] P2[4-8] P3[8-12] P4[12-16] P1[16-20] P3[20-24] P4[24-25] P3[25-26]` | **18,25** | **11,75** | **4,50** | 7 |
| `q = 6` | `P1[0-6] P2[6-10] P3[10-16] P4[16-21] P1[21-23] P3[23-26]` | **18,50** | **12,00** | **6,50** | 5 |

Un quantum pequeño (`q = 2`) reduce el **tiempo promedio de respuesta** a **2,00**, ideal para interactividad, pero genera **12 cambios de contexto**. Al crecer el quantum (`q = 4` y `q = 6`), bajan los cambios de contexto (`7` y `5`) y el comportamiento se acerca al de FCFS.

#### Prioridades y SRTF con el Conjunto 2 (`P1..P5`, uso de CPU 100,00 %)

| Algoritmo | Diagrama de Gantt | Retorno prom. | Espera prom. | Respuesta prom. | Cambios |
|---|---|---|---|---|---|
| Prioridad (no aprop.) | `P1[0-10] P2[10-13] P4[13-14] P5[14-18] P3[18-24]` | **11,80** | **7,00** | **7,00** | 4 |
| Prioridad (aprop.) | `P1[0-2] P2[2-5] P1[5-6] P4[6-7] P1[7-14] P5[14-18] P3[18-24]` | **9,60** | **4,80** | **4,00** | 6 |
| SRTF *(opcional)* | `P1[0-2] P2[2-5] P3[5-6] P4[6-7] P3[7-12] P5[12-16] P1[16-24]` | **8,80** | **4,00** | **1,00** | 6 |

- En **Prioridad apropiativa**, `P2` (prioridad 1) desaloja a `P1` (prioridad 2) en t = 2 y `P4` (prioridad 1) vuelve a desalojarlo en t = 6; en t = 8 llega `P5` con la misma prioridad 2 que `P1`, así que `P1` no es desalojado.
- **SRTF** logra los menores promedios de retorno (**8,80**), espera (**4,00**) y respuesta (**1,00**) del conjunto, confirmando su optimalidad teórica.

*(El detalle por proceso de los Conjuntos 1, 2 y 3 se encuentra en `docs/round_robin_esperado.md` y `docs/prioridades_esperado.md`, listo para cotejar 100 % con la hoja de Excel de Paola.)*

---

## 7. Solución de problemas

| Problema | Causa probable | Solución |
|---|---|---|
| `build` dice «[ERROR] No se encontro el compilador cl.exe». | Se abrió la consola normal de Windows. | Abrir **x64 Native Tools Command Prompt for VS** desde el menú Inicio y repetir. |
| `"vswhere.exe" no se reconoce…` al abrir la consola de las Build Tools. | Aviso del instalador de Visual Studio. | Se puede ignorar si después aparece «Environment initialized for: 'x64'». |
| CMake Tools no muestra ningún kit de Visual Studio. | Las Build Tools se instalaron sin la carga de trabajo de C++. | Abrir el *Visual Studio Installer*, pulsar **Modificar** y marcar **Desarrollo para el escritorio con C++**. |
| Las tildes o los recuadros se ven como símbolos raros. | La consola no está en UTF-8 (consolas antiguas). | El programa activa UTF-8 al iniciar; si aun así se ven mal, usar **Terminal de Windows** (Windows 11 la trae por defecto). |
| «No se pudo abrir el archivo…» | La ruta está mal escrita o es relativa a otra carpeta. | Escribir la ruta completa (`C:\Simulador\data\conjunto1.txt`) o ejecutar el programa desde su propia carpeta. |
| «Línea N: …» al cargar un archivo. | Esa línea tiene un dato inválido. | Leer el motivo, corregir la línea con el Bloc de notas y volver a cargar. Las demás líneas sí se cargaron. |
| «El ID … ya apareció en una línea anterior». | Dos procesos con el mismo ID. | Cambiar uno de los ID. Se conserva el primero. |
| «… debe ser un número entero, sin decimales». | Se escribió `2.5` o `2,5`. | Los tiempos son unidades enteras: usar `2` o `3`. |
| Aparecen códigos como `[32m` o `[0m` en el texto. | La consola no interpreta colores (consolas antiguas). | Menú principal → `4` Configurar parámetros → `3` para desactivar los colores. |
| Se rechaza el quantum. | Es 0, negativo o tiene letras. | Escribir un entero mayor que 0. |
| «No hay procesos para simular». | La lista está vacía. | Cargar un archivo, crear procesos a mano o generarlos al azar. |
| Windows bloquea el ejecutable («Windows protegió su PC»). | El programa no está firmado digitalmente. | **Más información → Ejecutar de todas formas**. |
| El antivirus borra el `.exe` recién compilado. | Falso positivo con ejecutables nuevos. | Restaurarlo desde la cuarentena y agregar la carpeta `bin\` a las exclusiones. |

---

## 8. Referencias

- Tanenbaum, A. S. y Bos, H. (2023). *Modern operating systems* (5.ª ed.). Pearson. ⟦PENDIENTE: unificar edición con el anteproyecto, que cita la 4.ª (punto 25 del plan)⟧
- Silberschatz, A., Galvin, P. B. y Gagne, G. (2018). *Operating system concepts* (10.ª ed.). Wiley.
- Lara Jr., G. (2026). *Enunciado del proyecto: Simulador de algoritmos de planificación de CPU con análisis de rendimiento*. UCAB.
