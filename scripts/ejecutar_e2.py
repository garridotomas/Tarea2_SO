#!/usr/bin/env python3
"""Ejecuta el experimento E2 y guarda las mediciones y sus promedios."""

import csv
from pathlib import Path
from statistics import mean
import subprocess
import sys


RAIZ = Path(__file__).resolve().parents[1]
REPETICIONES = 5
CASOS = (
    (1, 1, 20, 500, 500),
    (6, 2, 100, 200, 500),
    (2, 6, 100, 500, 200),
    (8, 8, 10000, 0, 0),
    (8, 1, 200, 1000, 100),
)
CAMPOS_CASO = ("L", "E", "K", "dur_lec_us", "dur_esc_us")
METRICAS = {
    "pared_s": ("Tiempo pared (s)", float),
    "cpu_s": ("Tiempo CPU (s)", float),
    "espera_lec_prom_us": ("Espera promedio lectoras (us)", float),
    "espera_lec_max_us": ("Espera maxima lectoras (us)", float),
    "espera_esc_prom_us": ("Espera promedio escritoras (us)", float),
    "espera_esc_max_us": ("Espera maxima escritoras (us)", float),
    "max_lectoras_simultaneas": ("Maximo lectoras simultaneas", int),
}
FALLOS_ATOMIC = {
    "fallos_ocupado": ("Fallos recurso ocupado", int),
    "fallos_escritoras_esperando": ("Fallos escritoras esperando", int),
    "fallos_cas": ("Fallos CAS", int),
}


def medir(modo, parametros):
    comando = [str(RAIZ / "rw"), modo, "escritores", *map(str, parametros), "notraza"]
    ejecucion = subprocess.run(
        comando, cwd=RAIZ, capture_output=True, text=True, timeout=120
    )
    if ejecucion.returncode != 0:
        detalle = ejecucion.stderr.strip() or ejecucion.stdout.strip()
        raise ValueError(f"{' '.join(comando)} devolvió {ejecucion.returncode}: {detalle}")

    resumen = dict(
        linea.split(": ", 1) for linea in ejecucion.stdout.splitlines() if ": " in linea
    )
    _, escritoras, operaciones, _, _ = parametros
    version = escritoras * operaciones
    esperado = {
        "Modo": modo,
        "Politica": "escritores",
        "Correcto": "SI",
        "Version final": f"{version} / esperada: {version}",
        "Doble version final": f"{2 * version} / esperada: {2 * version}",
        "Inconsistencias": "0",
        "Violaciones de exclusion": "0",
    }
    for etiqueta, valor in esperado.items():
        if resumen.get(etiqueta) != valor:
            raise ValueError(f"{modo} {parametros}: se esperaba {etiqueta} = {valor}")
    if "Politica OK" in resumen or "Evidencia" in resumen:
        raise ValueError(f"{modo} {parametros}: se encontró un resumen de traza en E2")

    campos = METRICAS if modo == "cond" else METRICAS | FALLOS_ATOMIC
    medicion = {campo: convertir(resumen[etiqueta]) for campo, (etiqueta, convertir) in campos.items()}
    if modo == "atomic":
        medicion["fallos_total"] = sum(medicion[campo] for campo in FALLOS_ATOMIC)
    return medicion


def guardar_csv(ruta, campos, filas):
    with ruta.open("w", encoding="utf-8", newline="") as archivo:
        escritor = csv.DictWriter(archivo, fieldnames=campos, lineterminator="\n")
        escritor.writeheader()
        escritor.writerows(filas)


def main():
    modos = ("cond", "atomic")
    mediciones = []
    promedios = []
    campos_metricas = [*METRICAS, *FALLOS_ATOMIC, "fallos_total"]
    for caso, parametros in enumerate(CASOS, start=1):
        configuracion = {"caso": caso, **dict(zip(CAMPOS_CASO, parametros))}
        por_modo = {modo: [] for modo in modos}
        for repeticion in range(1, REPETICIONES + 1):
            orden = modos if repeticion % 2 == 1 else modos[::-1]
            for modo in orden:
                valores = medir(modo, parametros)
                por_modo[modo].append(valores)
                mediciones.append({
                    **configuracion,
                    "modo": modo,
                    "repeticion": repeticion,
                    **valores,
                })

        for modo, corridas in por_modo.items():
            promedio = {
                campo: f"{mean(corrida[campo] for corrida in corridas):.6f}"
                for campo in corridas[0]
            }
            promedios.append({
                **configuracion,
                "modo": modo,
                "corridas": len(corridas),
                **promedio,
            })
        print(f"Caso {caso}: {REPETICIONES} corridas correctas por modo", flush=True)

    destino = RAIZ / "results" / "e2"
    destino.mkdir(parents=True, exist_ok=True)
    campos_comunes = ["caso", *CAMPOS_CASO, "modo"]
    guardar_csv(destino / "mediciones.csv", [*campos_comunes, "repeticion", *campos_metricas], mediciones)
    guardar_csv(destino / "promedios.csv", [*campos_comunes, "corridas", *campos_metricas], promedios)


if __name__ == "__main__":
    try:
        main()
    except FileNotFoundError as error:
        sys.exit(f"E2: {error}. Ejecuta make desde la raíz del repositorio.")
    except (KeyError, OSError, ValueError, subprocess.TimeoutExpired) as error:
        sys.exit(f"E2: {error}")
