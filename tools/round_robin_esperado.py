"""
Archivo     : tools/round_robin_esperado.py
Proyecto    : Simulador de Algoritmos de Planificación de CPU
Responsable : José Oropeza (Guardián de Pruebas y Archivos) - Equipo 6

Descripción :
    Calcula los resultados esperados de Round Robin para data/conjunto1-3.txt
    con quantum 2, 4 y 6. Es un cálculo independiente del código C++ (no lo
    usa), para cotejarlo con la hoja de Excel de la Analista y con
    round_robin.cpp cuando exista.

    Convenciones (las mismas del motor, ver README y Core/scheduler.h):
      - Reloj desde 0; tiempo en unidades enteras.
      - Llegadas simultáneas: en el orden del archivo.
      - Un proceso que agota su quantum sin nadie más en la cola sigue en la
        CPU (no cuenta cambio de contexto).
      - Cambio de contexto: cada vez que la CPU pasa a un proceso distinto del
        último que la usó (la CPU ociosa no cuenta).
    Caso pendiente de acordar (punto 18 del plan): un proceso llega en el
    mismo instante en que otro agota su quantum.
      - Convención A (propuesta del README): entra primero el que llega.
      - Convención B: entra primero el desalojado.

Uso: python tools/round_robin_esperado.py [--csv archivo.csv]
"""
import argparse
import csv
import os
from collections import deque

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
CONJUNTOS = ["conjunto1.txt", "conjunto2.txt", "conjunto3.txt"]
QUANTUMS = [2, 4, 6]


def leer(path):
    """Lee un archivo de procesos (formato de docs/formato_archivos.md)."""
    procesos = []
    with open(path, encoding="utf-8-sig") as f:
        for linea in f:
            linea = linea.strip()
            if not linea or linea.startswith("#"):
                continue
            campos = linea.replace(",", " ").replace(";", " ").split()
            pid, llegada, rafaga = campos[0], int(campos[1]), int(campos[2])
            procesos.append({"id": pid, "llegada": llegada, "rafaga": rafaga})
    return procesos


def round_robin(procesos, quantum, llega_primero=True):
    """Simula Round Robin. Devuelve (gantt, por_proceso, cambios, total, ocupado)."""
    orden = sorted(range(len(procesos)), key=lambda i: procesos[i]["llegada"])  # estable
    restante = [p["rafaga"] for p in procesos]
    inicio = [None] * len(procesos)
    fin = [None] * len(procesos)
    cola = deque()
    sig = 0          # siguiente posición de 'orden' por admitir
    t = 0
    gantt = []       # [id, inicio, fin]
    ultimo = None
    cambios = 0

    def admitir_hasta(instante):
        nonlocal sig
        while sig < len(orden) and procesos[orden[sig]]["llegada"] <= instante:
            cola.append(orden[sig])
            sig += 1

    def tramo(pid, a, b):
        if gantt and gantt[-1][0] == pid and gantt[-1][2] == a:
            gantt[-1][2] = b
        else:
            gantt.append([pid, a, b])

    admitir_hasta(t)
    while any(r > 0 for r in restante):
        if not cola:
            proxima = procesos[orden[sig]]["llegada"]
            tramo("IDLE", t, proxima)
            t = proxima
            admitir_hasta(t)
            continue
        i = cola.popleft()
        if inicio[i] is None:
            inicio[i] = t
        if ultimo is not None and ultimo != procesos[i]["id"]:
            cambios += 1
        ultimo = procesos[i]["id"]
        usa = min(quantum, restante[i])
        tramo(procesos[i]["id"], t, t + usa)
        t += usa
        restante[i] -= usa
        if restante[i] == 0:
            fin[i] = t
            admitir_hasta(t)
        else:
            if llega_primero:
                admitir_hasta(t)
                cola.append(i)
            else:
                admitir_hasta(t - 1)   # los que llegaron durante el quantum
                cola.append(i)
                admitir_hasta(t)       # los que llegan justo ahora, detrás

    filas = []
    for i, p in enumerate(procesos):
        retorno = fin[i] - p["llegada"]
        filas.append({
            "id": p["id"], "llegada": p["llegada"], "rafaga": p["rafaga"],
            "inicio": inicio[i], "fin": fin[i], "retorno": retorno,
            "espera": retorno - p["rafaga"], "respuesta": inicio[i] - p["llegada"],
        })
    ocupado = sum(p["rafaga"] for p in procesos)
    return gantt, filas, cambios, t, ocupado


def dec(x):
    """Dos decimales con coma, como en el informe."""
    return f"{x:.2f}".replace(".", ",")


def resumen(filas, total, ocupado):
    n = len(filas)
    return {
        "retorno": sum(f["retorno"] for f in filas) / n,
        "espera": sum(f["espera"] for f in filas) / n,
        "respuesta": sum(f["respuesta"] for f in filas) / n,
        "cpu": 100.0 * ocupado / total,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", help="guardar todos los resultados por proceso en un CSV")
    args = ap.parse_args()

    filas_csv = []
    for nombre in CONJUNTOS:
        procesos = leer(os.path.join(DATA, nombre))
        print(f"\n### {nombre}\n")
        print("| Quantum | Convención | Gantt | Retorno prom. | Espera prom. | "
              "Respuesta prom. | Uso de CPU | Cambios de contexto |")
        print("|---|---|---|---|---|---|---|---|")
        detalle = []
        for q in QUANTUMS:
            res = {}
            for conv, llega_primero in (("A", True), ("B", False)):
                gantt, filas, cambios, total, ocupado = round_robin(procesos, q, llega_primero)
                res[conv] = (gantt, filas, cambios, total, ocupado)
            iguales = res["A"][0] == res["B"][0]
            for conv in (("A",) if iguales else ("A", "B")):
                gantt, filas, cambios, total, ocupado = res[conv]
                r = resumen(filas, total, ocupado)
                g = " · ".join(f"{x[0]} {x[1]}-{x[2]}" for x in gantt)
                etiqueta = "A = B" if iguales else conv
                print(f"| {q} | {etiqueta} | {g} | {dec(r['retorno'])} | {dec(r['espera'])} | "
                      f"{dec(r['respuesta'])} | {dec(r['cpu'])} % | {cambios} |")
                detalle.append((q, etiqueta, filas))
                for f in filas:
                    filas_csv.append([nombre, q, etiqueta, f["id"], f["llegada"], f["rafaga"],
                                      f["inicio"], f["fin"], f["retorno"], f["espera"],
                                      f["respuesta"]])
        print("\nPor proceso (retorno / espera / respuesta):\n")
        for q, etiqueta, filas in detalle:
            datos = ", ".join(f"{f['id']} {f['retorno']}/{f['espera']}/{f['respuesta']}" for f in filas)
            print(f"- q = {q} ({etiqueta}): {datos}")

    if args.csv:
        with open(args.csv, "w", newline="", encoding="utf-8-sig") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(["Conjunto", "Quantum", "Convencion", "ID", "Llegada", "Rafaga",
                        "Inicio", "Fin", "Retorno", "Espera", "Respuesta"])
            w.writerows(filas_csv)
        print(f"\nCSV guardado en {args.csv}")


if __name__ == "__main__":
    main()
