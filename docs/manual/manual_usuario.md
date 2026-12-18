# Manual de usuario · Simulador de Algoritmos de Planificación de CPU

**Universidad Católica Andrés Bello · Facultad de Ingeniería · Sistemas Operativos**
**Profesor:** Gustavo Lara Jr. · **Equipo 6:** Franco Luca Medina, José Oropeza, Nadibeth Buiz, Paola Zambrano y Samuel Parra
**Versión:** borrador 0.1 (18/12/2026) · **Redacción:** José Oropeza (Guardián de Pruebas y Archivos)

> **Notas del borrador (se eliminan en la versión final).**
> - Las partes marcadas con ⟦PENDIENTE⟧ dependen de módulos que aún no están en el repositorio: el menú (`UI/interface.cpp`, Franco), las tablas y el Gantt (`UI/results_display.cpp`, Franco), Round Robin y Prioridades (Samuel) y las métricas (`Core/metrics.cpp`, Paola).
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
| **Prioridades** | ⟦PENDIENTE: con o sin desalojo⟧ | Elige el proceso de mayor prioridad. ⟦PENDIENTE: confirmar que el número menor es la prioridad más alta⟧ |

Reglas de desempate comunes: si dos procesos llegan al mismo tiempo, se atienden en el orden de la lista (el orden del archivo o en que se crearon). En SJF, si dos ráfagas son iguales, gana el que llegó primero.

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

1. Descomprimir `⟦PENDIENTE: nombre del .zip de entrega⟧` en una carpeta, por ejemplo `C:\Simulador`.
2. Abrir la carpeta. Debe contener `⟦PENDIENTE: simulador.exe⟧`, la carpeta `data\` con los archivos de ejemplo y este manual.
3. Hacer doble clic en el ejecutable, o abrir una terminal en esa carpeta y escribir `⟦PENDIENTE: simulador.exe⟧`.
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
./build/⟦PENDIENTE: nombre del ejecutable⟧
```

⟦CAPTURA: VS Code con el kit elegido⟧

---

## 4. Guía de uso

⟦PENDIENTE: esta sección se completa cuando exista `UI/interface.cpp`. Las opciones siguientes son las que exige el enunciado (sección 3.4) y deben ajustarse a los nombres y números reales del menú.⟧

### 4.1 Pantalla principal

Al iniciar, el programa muestra el **Panel de Control** con la lista de procesos cargada (vacía al principio) y las opciones del menú. Se elige una opción escribiendo su número y pulsando Enter. Si se escribe algo que no es una opción válida, el programa avisa y vuelve a preguntar; nunca se cierra por un dato mal escrito.

⟦CAPTURA: menú principal⟧

### 4.2 Cargar procesos

Hay tres formas de crear la lista de procesos:

- **Desde un archivo.** Escribir la ruta del archivo, por ejemplo `data\conjunto1.txt`. Si alguna línea tiene un error, el programa muestra el número de línea y el motivo, y ⟦PENDIENTE: confirmar con Franco⟧ pregunta si se desea simular con las líneas válidas. El formato se explica en la sección 5.
- **A mano.** Escribir el ID, la llegada, la ráfaga y la prioridad de cada proceso. El programa propone el siguiente ID libre (P1, P2…) y rechaza un ID repetido, una ráfaga de 0 o un tiempo negativo, sin borrar lo que ya se cargó. También se pueden **editar** y **eliminar** procesos.
- **Al azar.** Indicar cuántos procesos (de 1 a 100) y los rangos de llegada, ráfaga y prioridad. El programa muestra la **semilla** usada: con la misma semilla se obtiene otra vez la misma lista, útil para repetir un ejemplo.

⟦CAPTURA: carga del Conjunto 1 desde archivo⟧
⟦CAPTURA: archivo con errores y mensajes por línea⟧

### 4.3 Elegir el algoritmo y configurarlo

- Elegir FCFS, SJF, Round Robin o Prioridades.
- En **Round Robin** se pide el *quantum*: un número entero mayor que 0. ⟦PENDIENTE: valor máximo permitido⟧
- En **Prioridades** se usan las prioridades de cada proceso. ⟦PENDIENTE: convención y modalidad⟧

### 4.4 Ejecutar y leer los resultados

Al ejecutar, el programa muestra:

1. **Diagrama de Gantt** en texto: cada bloque es un proceso con su instante de inicio y fin; `IDLE` indica CPU ociosa.
2. **Tabla por proceso:** llegada, ráfaga, inicio, fin, retorno, espera y respuesta.
3. **Métricas del sistema:** retorno promedio, espera promedio, uso de CPU y cambios de contexto.

⟦CAPTURA: Gantt y tabla de FCFS con el Conjunto 1⟧

### 4.5 Comparar algoritmos

La opción de comparación ejecuta todos los algoritmos con la misma lista y muestra una **tabla comparativa**, **gráficos de barras** de las métricas y la **conclusión automática** con el mejor algoritmo. ⟦PENDIENTE: criterio de «mejor algoritmo» que defina Paola (métrica principal y desempate)⟧

⟦CAPTURA: tabla comparativa y gráfico de barras⟧

### 4.6 Guardar la lista de procesos

⟦PENDIENTE: confirmar con Franco si el menú incluye esta opción⟧ La lista actual se puede guardar en un archivo de texto con el mismo formato que se lee, por ejemplo para conservar una lista generada al azar.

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

### 6.4 Round Robin y Prioridades

⟦PENDIENTE: ejemplo con el Conjunto 1 y quantum 2, 4 y 6, y ejemplo de Prioridades, con los valores validados en la hoja de Excel de Paola⟧

---

## 7. Solución de problemas

| Problema | Causa probable | Solución |
|---|---|---|
| `build` dice «[ERROR] No se encontro el compilador cl.exe». | Se abrió la consola normal de Windows. | Abrir **x64 Native Tools Command Prompt for VS** desde el menú Inicio y repetir. |
| `"vswhere.exe" no se reconoce…` al abrir la consola de las Build Tools. | Aviso del instalador de Visual Studio. | Se puede ignorar si después aparece «Environment initialized for: 'x64'». |
| CMake Tools no muestra ningún kit de Visual Studio. | Las Build Tools se instalaron sin la carga de trabajo de C++. | Abrir el *Visual Studio Installer*, pulsar **Modificar** y marcar **Desarrollo para el escritorio con C++**. |
| Las tildes o los recuadros se ven como símbolos raros. | La consola no está en UTF-8 (consolas antiguas). | Usar **Terminal de Windows** o Windows 11. ⟦PENDIENTE: confirmar que la interfaz activa UTF-8 al iniciar⟧ |
| «No se pudo abrir el archivo…» | La ruta está mal escrita o es relativa a otra carpeta. | Escribir la ruta completa (`C:\Simulador\data\conjunto1.txt`) o ejecutar el programa desde su propia carpeta. |
| «Línea N: …» al cargar un archivo. | Esa línea tiene un dato inválido. | Leer el motivo, corregir la línea con el Bloc de notas y volver a cargar. Las demás líneas sí se cargaron. |
| «El ID … ya apareció en una línea anterior». | Dos procesos con el mismo ID. | Cambiar uno de los ID. Se conserva el primero. |
| «… debe ser un número entero, sin decimales». | Se escribió `2.5` o `2,5`. | Los tiempos son unidades enteras: usar `2` o `3`. |
| Se rechaza el quantum. | Es 0, negativo o tiene letras. | Escribir un entero mayor que 0. |
| «No hay procesos para simular». | La lista está vacía. | Cargar un archivo, crear procesos a mano o generarlos al azar. |
| Windows bloquea el ejecutable («Windows protegió su PC»). | El programa no está firmado digitalmente. | **Más información → Ejecutar de todas formas**. |
| El antivirus borra el `.exe` recién compilado. | Falso positivo con ejecutables nuevos. | Restaurarlo desde la cuarentena y agregar la carpeta `bin\` a las exclusiones. |

---

## 8. Referencias

- Tanenbaum, A. S. y Bos, H. (2023). *Modern operating systems* (5.ª ed.). Pearson. ⟦PENDIENTE: unificar edición con el anteproyecto, que cita la 4.ª (punto 25 del plan)⟧
- Silberschatz, A., Galvin, P. B. y Gagne, G. (2018). *Operating system concepts* (10.ª ed.). Wiley.
- Lara Jr., G. (2026). *Enunciado del proyecto: Simulador de algoritmos de planificación de CPU con análisis de rendimiento*. UCAB.
