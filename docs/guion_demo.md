# Guion de la demostración en vivo (15 minutos)

**Equipo 6 · Coordina: José Oropeza (Guardián, responsable de la Fase 5)** · Borrador 0.3 · 19/12/2026

Demostración de la semana 14 ante el Prof. Gustavo Lara Jr. Participan los cinco integrantes. Debe mostrar el simulador funcionando, la comparación de resultados, las conclusiones y las lecciones aprendidas (enunciado 11.4).

> **Notas del borrador.**
> - La interfaz de Franco ya está en `main` (PR #14). Las opciones del menú van entre paréntesis, por ejemplo **(menú 1 → 1)** = opción 1 del menú principal y luego opción 1. Todas las cifras y pasos se comprobaron el 19/12 con `bin\simulador.exe`.
> - ⟦PENDIENTE⟧ marca solo lo que se decide en el ensayo o con el profesor.
> - ⟦PENDIENTE: confirmar con el profesor⟧ si los 15 minutos incluyen las diapositivas o si la presentación va aparte. Este guion supone **15 minutos de demo en vivo**, con las diapositivas solo como apoyo al inicio y al cierre.

---

## 1. Resumen de turnos

| Tramo | Minuto | Quién | Qué se muestra | Archivo |
|---|---|---|---|---|
| 1 | 0:00 – 1:00 | Samuel | Presentación del equipo y del problema | Diapositivas 1-2 |
| 2 | 1:00 – 3:30 | José | Cargar procesos: archivo, archivo con errores, al azar | `conjunto1.txt`, `ejemplo_con_errores.txt` |
| 3 | 3:30 – 6:00 | Nadibeth | FCFS y SJF: Gantt, estados, empates y CPU ociosa | `conjunto1.txt`, `conjunto3.txt` |
| 4 | 6:00 – 9:00 | Samuel | Round Robin (quantum 2 y 4) y Prioridades | `conjunto1.txt`, `conjunto2.txt` |
| 5 | 9:00 – 11:30 | Paola | Tabla comparativa, gráficos y conclusión automática | `conjunto2.txt` |
| 6 | 11:30 – 13:00 | Franco | Robustez de la interfaz: entradas inválidas | lista ya cargada |
| 7 | 13:00 – 14:00 | José | Conclusiones y lecciones aprendidas | Diapositivas finales |
| — | 14:00 – 15:00 | — | **Margen** para imprevistos o la primera pregunta | — |

**Regla de oro:** quien habla no maneja el teclado. **Franco maneja el equipo toda la demo** (conoce el menú) y cada expositor le dicta la opción. Así no se pierde tiempo cambiando de lugar.

---

## 2. Guion detallado

### Tramo 1 · Samuel · 0:00 – 1:00 · Presentación

- Saludo y nombres con su rol (una frase cada uno, sin pasar al frente).
- El problema: un sistema operativo debe decidir qué proceso usa la CPU, y cada algoritmo da tiempos distintos.
- Qué hace el simulador: 4 algoritmos, Gantt, 6 métricas y una recomendación automática.
- Hecho en C++17, compila en Windows y macOS con CMake.

**Pantalla:** diapositiva de título; luego el simulador abierto en el menú principal.

### Tramo 2 · José · 1:00 – 3:30 · Carga de procesos

1. Cargar el Conjunto 1 **(menú 1 → 1)**. Mostrar el archivo abierto en el Bloc de notas al lado: «un proceso por línea, ID, llegada, ráfaga y prioridad; las líneas con # son comentarios».
2. Cargar el ejemplo con errores **(→ 4)**. Señalar que el programa **no se cierra**: lista las 7 líneas con error, con su número y el motivo, y pregunta si se cargan las 3 válidas (P1, P4 y P7); responder `S`.
   - Decir: «un dato con letras, una ráfaga de 0, un ID repetido o un decimal se informan uno por uno».
3. Generar procesos al azar **(→ 9)**: Enter en todos los rangos (5 procesos), `S` para que el primero llegue en t = 0 y semilla **6**. Sale P1 (0, 2, 3), P2 (4, 7, 4), P3 (4, 6, 1), P4 (8, 5, 3), P5 (8, 8, 1). Mencionar que con la misma semilla sale la misma lista.
4. Volver a cargar el Conjunto 1 **(→ 1)** y salir al menú principal **(→ 0)**.

### Tramo 3 · Nadibeth · 3:30 – 6:00 · Motor, FCFS y SJF

1. Ejecutar **FCFS** con el Conjunto 1 **(menú 2 → 1)**. Leer el Gantt: P1 0-8, P2 8-12, P3 12-21, P4 21-26.
   - Cifras: retorno promedio **15,25**, espera promedio **8,75**.
2. Ejecutar **SJF** con el mismo conjunto **(→ 2)**. El orden cambia a P1, P2, **P4**, P3.
   - Cifras: retorno **14,25**, espera **7,75**. «P4 deja de esperar detrás de P3, que es más largo».
3. Cargar el Conjunto 3 **(menú 1 → 3)** y ejecutar SJF **(menú 2 → 2)** para mostrar:
   - el tramo **IDLE** de 6 a 9 (nadie ha llegado);
   - el empate de t = 0 (P1 y P2 con ráfaga 3): gana el primero del archivo;
   - el uso de CPU **84,21 %** por esos 3 tiempos ociosos.
4. Si da el tiempo, pulsar **`T`** en la pantalla de resultados para ver la traza de estados (Nuevo → Listo → Ejecutando → Terminado, con el instante de cada cambio).

### Tramo 4 · Samuel · 6:00 – 9:00 · Round Robin y Prioridades

1. Cargar el Conjunto 1 **(menú 1 → 1)**. Ejecutar **Round Robin** **(menú 2 → 3)** con quantum `2` y luego con quantum `4`. El quantum elegido queda como valor por defecto (se ve en el estado del menú principal).
   - Con quantum 4: Gantt P1 0-4, P2 4-8, P3 8-12, P4 12-16, P1 16-20, P3 20-24, P4 24-25, P3 25-26; retorno **18,25**, espera **11,75**.
   - Con quantum 2: retorno **19,25**, espera **12,75**, respuesta **2,00**.
   - Mensaje: «con quantum más chico la respuesta mejora (2,00 contra 4,50), pero hay más cambios de contexto (12 contra 7)». Convención acordada: si un proceso llega justo cuando otro agota su quantum, entra primero el que llega.
2. Cargar el Conjunto 2 **(menú 1 → 2)** y ejecutar **Prioridades con desalojo** **(menú 2 → 4)** (el número menor es la prioridad más alta). Mostrar que P2 (prioridad 1) le quita la CPU a P1 en t = 2 y que en t = 8 P5, con la misma prioridad que P1, **no** lo desaloja. Retorno **9,60**, espera **4,80**.
   - Para contrastar, sin desalojo **(→ 5)**: retorno **11,80**, espera **7,00**.
3. Si sobra tiempo, mencionar **SRTF** (opcional, bonificación): en el Conjunto 2 da la menor espera de todos, **4,00**.

### Tramo 5 · Paola · 9:00 – 11:30 · Comparación y conclusión

1. Con el Conjunto 2 cargado, ejecutar la **comparación completa de 8 variantes** **(menú 3 → 2)**.
2. Leer la tabla comparativa (el ganador lleva ★) y los gráficos de barras:
   - Gana **SRTF** con espera **4,00**, frente a 4,80 de Prioridades con desalojo y 6,60 de SJF.
   - La mayor espera es la de Round Robin q = 4 (**9,00**).
   - Con los **4 obligatorios** **(menú 3 → 1)** gana **Prioridades con desalojo** con **4,80**. Ojo: ahí Round Robin usa el quantum actual; si en el tramo 4 quedó en 4, su espera es 9,00 (la mayor); con quantum 2 es 8,20 y la mayor pasa a ser la de FCFS (8,40).
   - Pulsar **`G`** para ver los Gantt de todos si el profesor lo pide.
3. Mostrar la **conclusión automática** y explicar el criterio: gana la **menor espera promedio**; si empatan, el menor retorno, luego la menor respuesta y luego menos cambios de contexto.
   - **No usar el Conjunto 1 para este tramo:** con los 8 algoritmos la conclusión es un empate entre SRTF y Prioridades con desalojo.
4. Explicar en una frase cada métrica: retorno = fin − llegada; espera = retorno − ráfaga; respuesta = primera vez en la CPU − llegada; uso de CPU = ocupado ÷ total.
5. Mencionar que los resultados se validaron contra Excel (`docs/validacion_metricas.xlsx`): **21 de 21 corridas y 105 de 105 procesos coinciden**, además de 1047 comprobaciones automáticas.

### Tramo 6 · Franco · 11:30 – 13:00 · Robustez de la interfaz

Mostrar en vivo que nada cierra el programa:

1. Escribir una letra en el menú principal → mensaje y vuelve a preguntar.
2. Quantum `0` y luego `abc` **(menú 4 → 1)** → se rechaza; luego escribir `2`.
3. Crear a mano un proceso con un ID que ya existe → «Ya existe un proceso con el ID…».
4. Cargar un archivo que no existe **(menú 1 → 5)**, por ejemplo `data\no_existe.txt` → «No se pudo abrir el archivo… Verifique la ruta y que el archivo exista».
5. Si sobra tiempo, exportar la última comparación **(menú 5)** a `resultados.csv` y abrirlo en Excel.

Cerrar con: «colores, tildes y Gantt en la consola de Windows, sin bibliotecas externas». El programa activa UTF-8 y los colores al iniciar; si la consola del equipo de la demo muestra códigos raros, apagarlos en **(menú 4 → 3)**.

### Tramo 7 · José · 13:00 – 14:00 · Conclusiones y lecciones

- **Conclusiones** (con los números que ya se vieron):
  - Ningún algoritmo gana siempre: depende del conjunto de procesos.
  - SJF y Prioridades con desalojo bajan la espera, pero pueden postergar a los procesos largos o de baja prioridad.
  - Round Robin reparte mejor la CPU (mejor respuesta), a cambio de más cambios de contexto.
- **Lecciones aprendidas** ⟦PENDIENTE: acordar 3 en el ensayo⟧. Propuestas:
  - Fijar las convenciones (empates, quantum, prioridad) **antes** de programar: cambian los resultados.
  - Validar contra cálculos independientes (Excel y script) encontró diferencias a tiempo.
  - Trabajar con ramas y pull requests revisados evitó romper lo que ya funcionaba.
- Agradecer e invitar a preguntas.

---

## 3. Preguntas probables y quién responde

| Pregunta | Responde | Respuesta corta |
|---|---|---|
| ¿Qué pasa si dos procesos llegan al mismo tiempo? | Nadibeth | Se atienden en el orden de la lista; en SJF el empate se rompe por llegada y luego por orden. |
| ¿Por qué el uso de CPU no es 100 %? | Paola | Porque hubo tiempos sin procesos listos (IDLE), y el reloj se cuenta desde 0. |
| ¿Cómo eligieron el quantum? | Samuel | Es configurable; probamos 2, 4 y 6 y mostramos el efecto en respuesta y cambios de contexto. |
| ¿Qué pasa con un archivo mal escrito? | José | Se cargan las líneas válidas y cada error se informa con su número de línea; el programa no se cierra. |
| ¿Cómo saben que los resultados están bien? | José y Paola | 1047 comprobaciones automáticas, cálculos a mano, scripts independientes y la hoja de Excel (21 de 21 corridas coinciden). |
| ¿Por qué consola y no interfaz gráfica? | Franco | se descartó Dear ImGui para no añadir dependencias gráficas ni configuración extra, mantener todo en C++17 puro compilando igual en Windows y macOS con CMake, y se compensó con consola avanzada (colores ANSI, tablas alineadas, Gantt por bloques y gráficos de barras). |
| ¿Hay inanición en Prioridades? | Samuel | Sí puede haberla: un proceso de baja prioridad puede esperar mucho. Se resolvería con envejecimiento (no implementado). |

---

## 4. Plan B

| Si falla… | Entonces… | Responsable |
|---|---|---|
| El equipo del aula no abre el ejecutable | Usar la laptop de respaldo con el paquete ya probado | José |
| Falta la carpeta `data` o una ruta | Escribir la ruta completa; copia de `data` en el escritorio y en la memoria USB | José |
| El programa se cierra o da un resultado raro | Seguir con la **grabación de la demo completa** (video de 15 min) desde el minuto del tramo | Franco |
| No hay proyector o no hay internet | Todo funciona sin internet; las diapositivas están en PDF en la USB | Samuel |
| Se acaba el tiempo | Saltar el paso 4 del tramo 3 y el paso 3 del tramo 2; nunca saltar el tramo 5 (comparación) | José (cronometra) |

**Copias del paquete:** memoria USB, Google Drive del equipo y la laptop de respaldo. Debe incluir el ejecutable, la carpeta `data`, las diapositivas en PDF, el manual en PDF y el video de respaldo.

---

## 5. Listas de verificación

### Una semana antes
- [ ] Ejecutable integrado en `main` y compilado en Windows (punto 22 del plan).
- [x] Decididas las convenciones de Round Robin y Prioridades, y el criterio del mejor algoritmo (README, 19/12).
- [ ] Paquete armado y probado en **el equipo donde será la demo** o en uno igual (FAQ 9).
- [ ] Grabar el video de respaldo.

### Ensayos
- [ ] **Ensayo 1** (con todos, cronometrado): seguir el guion tal cual y anotar el tiempo real de cada tramo.
- [ ] Ajustar los tramos que se pasen de tiempo.
- [ ] **Ensayo 2** (completo, en el equipo de la demo si es posible), incluido un fallo simulado para practicar el plan B.

### El día de la demo (30 minutos antes)
- [ ] Copiar el paquete al equipo y abrir el simulador una vez.
- [ ] Ampliar la fuente de la consola (que se lea desde el fondo del aula).
- [ ] Abrir `data\conjunto1.txt` en el Bloc de notas, listo al lado.
- [ ] Diapositivas abiertas en la primera página.
- [ ] Celulares en silencio; José con el cronómetro.

---

## 6. Cifras de referencia

Para decir en voz alta sin buscarlas. Fuentes: código de `main`, README, `docs/formato_archivos.md`, `docs/round_robin_esperado.md` y `docs/prioridades_esperado.md`.

| Conjunto | Algoritmo | Retorno prom. | Espera prom. | Respuesta prom. | Uso CPU |
|---|---|---|---|---|---|
| 1 | FCFS | 15,25 | 8,75 | 8,75 | 100,00 % |
| 1 | SJF | 14,25 | 7,75 | 7,75 | 100,00 % |
| 1 | Round Robin q = 2 | 19,25 | 12,75 | 2,00 | 100,00 % |
| 1 | Round Robin q = 4 | 18,25 | 11,75 | 4,50 | 100,00 % |
| 1 | Prioridades con desalojo | 13,00 | 6,50 | 4,25 | 100,00 % |
| 2 | FCFS | 13,20 | 8,40 | 8,40 | 100,00 % |
| 2 | SJF | 11,40 | 6,60 | 6,60 | 100,00 % |
| 2 | Prioridades con desalojo | 9,60 | 4,80 | 4,00 | 100,00 % |
| 2 | Prioridades sin desalojo | 11,80 | 7,00 | 7,00 | 100,00 % |
| 2 | Round Robin q = 4 | 13,80 | 9,00 | 4,40 | 100,00 % |
| 2 | SRTF | 8,80 | 4,00 | 1,00 | 100,00 % |
| 3 | SJF | 4,67 | 2,00 | 2,00 | 84,21 % |

Prioridades: número menor = prioridad más alta. Round Robin: entra primero el que llega. Todas las cifras se comprobaron el 19/12 corriendo el código real de `main` (ver `docs/bitacora_pruebas.md`).
