"""
Archivo     : tools/prioridades_esperado.py
Proyecto    : Simulador de Algoritmos de Planificación de CPU
Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6

Descripción :
    Calcula los resultados esperados de la planificación por Prioridades para
    data/conjunto1-3.txt, en sus dos modalidades:
      - sin desalojo (no apropiativa): el proceso elegido usa la CPU hasta
        terminar su ráfaga;
      - con desalojo (apropiativa): si llega un proceso de prioridad
        estrictamente más alta, le quita la CPU al que está ejecutando.
    Es un cálculo independiente del código C++, para cotejarlo con la hoja
    de Excel de la Analista y con priority.cpp cuando exista.

    Convenciones (las mismas del motor y de SJF, ver README):
      - Reloj desde 0; tiempo en unidades enteras.
      - Por omisión, el número MENOR es la prioridad MÁS ALTA (--mayor invierte).
      - Desempate: misma prioridad -> el que llegó primero -> el primero del
        archivo. Un empate nunca provoca desalojo.
      - Cambio de contexto: cada vez que la CPU pasa a un proceso distinto del
        último que la usó (la CPU ociosa y el primer despacho no cuentan).

Uso: python tools/prioridades_esperado.py [--mayor] [--csv archivo.csv]
"""
import argparse
import csv
import os

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
CONJUNTOS = ["conjunto1.txt", "conjunto2.txt", "conjunto3.txt"]


def leer(path):
    """Lee un archivo de procesos (formato de docs/formato_archivos.md)."""
    procesos = []
    with open(path, encoding="utf-8-sig") as f:
        for linea in f:
            linea = linea.strip()
            if not linea or linea.startswith("#"):
                continue
            c = linea.replace(",", " ").replace(";", " ").split()
            procesos.append({"id": c[0], "llegada": int(c[1]), "rafaga": int(c[2]),
                             "prioridad": int(c[3]) if len(c) > 3 else 0})
    return procesos


def prioridades(procesos, apropiativo, menor_es_mas_alta=True):
    """Simula unidad por unidad. Devuelve (gantt, filas, cambios, total, ocupado)."""
    n = len(procesos)
    restante = [p["rafaga"] for p in procesos]
    inicio = [None] * n
    fin = [None] * n
    signo = 1 if menor_es_mas_alta else -1

    def clave(i):  # menor clave = se elige primero
        return (signo * procesos[i]["prioridad"], procesos[i]["llegada"], i)

    t = 0
    actual = None    # índice del proceso en la CPU
    ultimo = None
    cambios = 0
    gantt = []

    def tramo(pid, a, b):
        if gantt and gantt[-1][0] == pid and gantt[-1][2] == a:
            gantt[-1][2] = b
        else:
            gantt.append([pid, a, b])

    while any(r > 0 for r in restante):
        listos = [i for i in range(n) if procesos[i]["llegada"] <= t and restante[i] > 0]
        if not listos:
            tramo("IDLE", t, t + 1)
            t += 1
            continue
        mejor = min(listos, key=clave)
        if actual is None or restante[actual] == 0:
            actual = mejor
        elif apropiativo and (signo * procesos[mejor]["prioridad"]
                              < signo * procesos[actual]["prioridad"]):
            actual = mejor   # desalojo: solo por prioridad estrictamente más alta
        # sin desalojo: 'actual' sigue hasta terminar
        if ultimo is not None and ultimo != actual:
            cambios += 1
        ultimo = actual
        if inicio[actual] is None:
            inicio[actual] = t
        tramo(procesos[actual]["id"], t, t + 1)
        restante[actual] -= 1
        t += 1
        if restante[actual] == 0:
            fin[actual] = t
            actual = None

    filas = []
    for i, p in enumerate(procesos):
        retorno = fin[i] - p["llegada"]
        filas.append({"id": p["id"], "llegada": p["llegada"], "rafaga": p["rafaga"],
                      "prioridad": p["prioridad"], "inicio": inicio[i], "fin": fin[i],
                      "retorno": retorno, "espera": retorno - p["rafaga"],
                      "respuesta": inicio[i] - p["llegada"]})
    return gantt, filas, cambios, t, sum(p["rafaga"] for p in procesos)


def dec(x):
    return f"{x:.2f}".replace(".", ",")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mayor", action="store_true",
                    help="el número MAYOR es la prioridad más alta")
    ap.add_argument("--csv", help="guardar los resultados por proceso en un CSV")
    args = ap.parse_args()
    menor = not args.mayor
    print(f"Convención: el número {'menor' if menor else 'mayor'} es la prioridad más alta")

    filas_csv = []
    for nombre in CONJUNTOS:
        procesos = leer(os.path.join(DATA, nombre))
        print(f"\n### {nombre}\n")
        print("| Modalidad | Gantt | Retorno prom. | Espera prom. | Respuesta prom. | "
              "Uso de CPU | Cambios de contexto |")
        print("|---|---|---|---|---|---|---|")
        detalle = []
        for modalidad, apro in (("Sin desalojo", False), ("Con desalojo", True)):
            gantt, filas, cambios, total, ocupado = prioridades(procesos, apro, menor)
            k = len(filas)
            g = " · ".join(f"{x[0]} {x[1]}-{x[2]}" for x in gantt)
            print(f"| {modalidad} | {g} | {dec(sum(f['retorno'] for f in filas) / k)} | "
                  f"{dec(sum(f['espera'] for f in filas) / k)} | "
                  f"{dec(sum(f['respuesta'] for f in filas) / k)} | "
                  f"{dec(100.0 * ocupado / total)} % | {cambios} |")
            detalle.append((modalidad, filas))
            for f in filas:
                filas_csv.append([nombre, "menor" if menor else "mayor", modalidad, f["id"],
                                  f["llegada"], f["rafaga"], f["prioridad"], f["inicio"],
                                  f["fin"], f["retorno"], f["espera"], f["respuesta"]])
        print("\nPor proceso (retorno / espera / respuesta):\n")
        for modalidad, filas in detalle:
            datos = " · ".join(f"{f['id']} {f['retorno']}/{f['espera']}/{f['respuesta']}"
                               for f in filas)
            print(f"- {modalidad}: {datos}")

    if args.csv:
        with open(args.csv, "w", newline="", encoding="utf-8-sig") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(["Conjunto", "Prioridad_mas_alta", "Modalidad", "ID", "Llegada",
                        "Rafaga", "Prioridad", "Inicio", "Fin", "Retorno", "Espera",
                        "Respuesta"])
            w.writerows(filas_csv)
        print(f"\nCSV guardado en {args.csv}")


if __name__ == "__main__":
    main()
