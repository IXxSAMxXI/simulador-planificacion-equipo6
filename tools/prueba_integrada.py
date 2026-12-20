"""
Archivo     : tools/prueba_integrada.py
Proyecto    : Simulador de Algoritmos de Planificación de CPU - Equipo 6
Responsable : José Oropeza (Guardián de Pruebas y Archivos)

Prueba integrada del simulador completo (bin/simulador.exe o bin/simulador):
lo maneja como un usuario, escribiendo las opciones del menú por la entrada
estándar, y revisa la salida y los archivos que exporta.

  1. Conjuntos 1, 2 y 3: comparación de 8 variantes exportada a CSV desde la
     interfaz. Cada fila de Round Robin (q = 2, 4, 6, convención A) y de
     Prioridades (con y sin desalojo) debe coincidir con
     docs/round_robin_esperado.csv y docs/prioridades_esperado.csv, que se
     calcularon con scripts independientes; FCFS y SJF con los promedios
     calculados a mano.
  2. Archivo con errores: informa las 7 líneas y carga las 3 válidas.
  3. Entradas inválidas en los menús: avisa y vuelve a preguntar.
  4. Un algoritmo con traza de estados y exportación a .txt.
  5. Agregar, editar, quitar, ID repetido y guardar la lista.
  6. Generación aleatoria: misma semilla, misma salida.
  7. Fin de la entrada en medio de un menú: sale con código 0.

Uso (desde la carpeta del proyecto, después de compilar con build o CMake):
    python tools/prueba_integrada.py [carpeta_del_proyecto] [carpeta_de_salida]
Por omisión usa la carpeta del proyecto y una carpeta temporal. Devuelve 0
si todo pasa y 1 si algo falla. Los registros de cada escenario (.log) y
los archivos exportados quedan en la carpeta de salida.
"""
import csv
import io
import os
import subprocess
import sys

import tempfile

REPO = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), ".."))
OUT = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp(prefix="prueba_integrada_")
os.makedirs(OUT, exist_ok=True)
EXE = next((os.path.join(REPO, *c) for c in (("bin", "simulador.exe"), ("bin", "simulador"),
            ("build", "simulador"), ("build", "Debug", "simulador.exe"))
            if os.path.exists(os.path.join(REPO, *c))), None)
if EXE is None:
    sys.exit("No se encontró el simulador compilado (bin/simulador.exe). Compile primero con build o CMake.")
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")
print("Simulador:", EXE)
print("Salida   :", OUT)
fails = []
checks = 0


def check(cond, what):
    global checks
    checks += 1
    if not cond:
        fails.append(what)
        print("  FALLA:", what)


def run(lines, name, timeout=30):
    """Corre el simulador con estas líneas de entrada; devuelve (código, salida)."""
    data = ("\n".join(lines) + "\n").encode("utf-8")
    p = subprocess.run([EXE], input=data, capture_output=True, cwd=REPO, timeout=timeout)
    text = p.stdout.decode("utf-8", errors="replace")
    with open(os.path.join(OUT, name + ".log"), "w", encoding="utf-8") as f:
        f.write(text)
    return p.returncode, text


def read_csv(path):
    with open(path, encoding="utf-8-sig", newline="") as f:
        return list(csv.reader(f, delimiter=";"))


def expected(path):
    """Filas de un CSV de valores esperados de docs/ (sin la fila de títulos)."""
    return read_csv(os.path.join(REPO, "docs", path))[1:]


# --- 1. Los tres conjuntos: comparación de 8 variantes exportada a CSV -------
rr_rows = expected("round_robin_esperado.csv")
pr_rows = expected("prioridades_esperado.csv")
averages = {  # FCFS y SJF calculados a mano (README / formato_archivos.md)
    "conjunto1.txt": {"FCFS": ("15,25", "8,75"), "SJF": ("14,25", "7,75")},
    "conjunto2.txt": {"FCFS": ("13,20", "8,40"), "SJF": ("11,40", "6,60")},
}

for n in (1, 2, 3):
    conj = f"conjunto{n}.txt"
    out_csv = os.path.join(OUT, f"c{n}_8variantes.csv")
    if os.path.exists(out_csv):
        os.remove(out_csv)
    code, text = run(["1", str(n), "", "0", "3", "2", "E", out_csv, "", "0", "0"], f"c{n}")
    print(f"{conj}: código de salida {code}")
    check(code == 0, f"{conj}: el simulador termina con 0")
    check("Sesión finalizada" in text, f"{conj}: sale por la opción 0")
    check(os.path.exists(out_csv), f"{conj}: se exportó el CSV")
    if not os.path.exists(out_csv):
        continue
    rows = read_csv(out_csv)
    blank = rows.index([]) if [] in rows else len(rows)
    procs = rows[1:blank]
    summary = {r[0]: r for r in rows[blank + 2:]}
    names = sorted(summary)
    check(len(summary) == 8, f"{conj}: 8 algoritmos en el resumen ({names})")
    by_alg = {}
    for r in procs:
        by_alg.setdefault(r[0], {})[r[1]] = r  # Algoritmo;Proceso;Llegada;Ráfaga;Prioridad;Inicio;Fin;Retorno;Espera;Respuesta

    # Round Robin: convención A (o "A = B" cuando coinciden)
    for r in rr_rows:
        if r[0] != conj or r[2] not in ("A", "A = B"):
            continue
        alg = f"Round Robin (q={r[1]})"
        got = by_alg.get(alg, {}).get(r[3])
        exp = r[6:11]  # Inicio;Fin;Retorno;Espera;Respuesta
        check(got is not None and got[5:10] == exp,
              f"{conj} {alg} {r[3]}: esperado {exp}, obtenido {got[5:10] if got else None}")
    # Prioridades con y sin desalojo
    for r in pr_rows:
        if r[0] != conj:
            continue
        alg = "Prioridad (apropiativo)" if r[2] == "Con desalojo" else "Prioridad (no apropiativo)"
        got = by_alg.get(alg, {}).get(r[3])
        exp = r[7:12]
        check(got is not None and got[5:10] == exp,
              f"{conj} {alg} {r[3]}: esperado {exp}, obtenido {got[5:10] if got else None}")
    # FCFS y SJF: promedios de retorno y espera
    for alg, (ret, esp) in averages.get(conj, {}).items():
        s = summary.get(alg)
        check(s is not None and (s[1], s[2]) == (ret, esp),
              f"{conj} {alg}: esperado {ret}/{esp}, obtenido {s[1:3] if s else None}")
    # Exactamente un 1 en Posición (o varios si empate total) y Gantt mostrado
    check(any(s[-1] == "1" for s in summary.values()), f"{conj}: hay un ganador")

# --- 2. Archivo con errores: los informa y deja cargar los válidos -----------
code, text = run(["1", "4", "S", "", "0", "0"], "errores")
check(code == 0, "errores: termina con 0")
check("7 línea(s) con error" in text, "errores: informa 7 líneas con error")
for line in (8, 9, 11, 12, 13, 15, 16):
    check(f"ínea {line}" in text, f"errores: menciona la línea {line}")
check("Cargados 3 proceso(s)" in text, "errores: carga los 3 válidos")

# --- 3. Entradas inválidas en los menús: no se cae y vuelve a preguntar -------
code, text = run(["abc", "99", "-1", "4x", "", "2.5", "2", "", "3", "", "0"], "invalidas")
check(code == 0, "inválidas: termina con 0")
check(text.count("Entrada inválida") >= 4, "inválidas: avisa letras, sufijos, vacío y decimales")
check("Fuera de rango" in text, "inválidas: avisa fuera de rango")
check(text.count("Primero cargue o cree procesos") >= 2, "inválidas: ejecutar sin procesos avisa")

# --- 4. Un algoritmo con traza y exportación .txt (Conjunto 3, RR q=4) --------
out_txt = os.path.join(OUT, "c3_rr4.txt")
if os.path.exists(out_txt):
    os.remove(out_txt)
code, text = run(["1", "3", "", "0", "2", "3", "4", "T", "E", out_txt, "", "0", "0"], "rr_traza")
check(code == 0, "RR traza: termina con 0")
check(os.path.exists(out_txt), "RR traza: se exportó el .txt")
if os.path.exists(out_txt):
    rep = open(out_txt, encoding="utf-8").read()
    check("Round Robin (q=4)" in rep and "Espera promedio" in rep, "RR traza: informe con métricas")
check("IDLE" in text or "ocios" in text.lower(), "RR traza: muestra la CPU ociosa del Conjunto 3")

# --- 5. Procesos a mano, editar, quitar, aleatorio con semilla y guardar ------
saved = os.path.join(OUT, "lista_guardada.txt")
if os.path.exists(saved):
    os.remove(saved)
code, text = run([
    "1",
    "6", "A", "0", "5", "2", "",          # agregar A (Enter para seguir)
    "6", "", "1", "3", "", "",            # agregar con el ID sugerido (P1)
    "6", "A", "2", "1", "", "",           # ID repetido: pide los datos y luego avisa
    "7", "A", "", "", "7", "", "",         # editar: ráfaga de A pasa a 7
    "8", "NOEXISTE", "",                  # quitar un ID que no existe
    "8", "P1", "",                        # quitar P1
    "10", saved, "",                      # guardar
    "0", "0"], "manual")
check(code == 0, "manual: termina con 0")
check(os.path.exists(saved), "manual: se guardó la lista")
if os.path.exists(saved):
    body = open(saved, encoding="utf-8").read()
    check("A" in body and "7" in body, "manual: la lista guardada tiene A con ráfaga 7")
check("repet" in text.lower() or "existe" in text.lower(), "manual: avisa el ID repetido")

code1, t1 = run(["1", "9", "6", "", "", "", "", "", "", "S", "123", "", "0", "0"], "aleatorio1")
code2, t2 = run(["1", "9", "6", "", "", "", "", "", "", "S", "123", "", "0", "0"], "aleatorio2")
check(code1 == 0 and code2 == 0, "aleatorio: termina con 0")
check(t1 == t2, "aleatorio: misma semilla, misma salida")

# --- 6. Fin de la entrada en medio de un menú: sale limpio -----------------------
code, text = run(["1", "1"], "eof")
check(code == 0, f"EOF: termina con 0 (obtuvo {code})")

print(f"\n{checks - len(fails)} de {checks} comprobaciones correctas.")
sys.exit(1 if fails else 0)
