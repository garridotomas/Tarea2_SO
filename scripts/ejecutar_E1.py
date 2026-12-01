import csv
import re
import subprocess
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
EJECUTABLE = RAIZ / "rw"
SALIDA = RAIZ / "results" / "E1"
SALIDA.mkdir(parents=True, exist_ok=True)

CASOS = [
    ("C1", 1, 1, 20, 500, 500),
    ("C2", 6, 2, 100, 200, 500),
    ("C3", 2, 6, 100, 500, 200),
    ("C4", 8, 8, 100, 0, 0),
    ("C5", 8, 1, 200, 1000, 100),
]

COMBINACIONES = [
    ("cond", "lectores"),
    ("cond", "escritores"),
    ("cond", "fifo"),
    ("atomic", "escritores"),
]

def campo(texto, nombre):
    patron = rf"^{re.escape(nombre)}:\s*(.*)$"
    encontrado = re.search(patron, texto, re.MULTILINE)
    return encontrado.group(1).strip() if encontrado else ""

def numero(texto, nombre):
    valor = campo(texto, nombre)
    encontrado = re.match(r"-?\d+", valor)
    return int(encontrado.group()) if encontrado else None

if not EJECUTABLE.exists():
    raise SystemExit("ERROR: primero ejecuta make")

resultados = []

for caso, L, E, K, dur_l, dur_e in CASOS:
    for modo, politica in COMBINACIONES:
        for repeticion in range(1, 6):

            comando = [
                str(EJECUTABLE), modo, politica,
                str(L), str(E), str(K),
                str(dur_l), str(dur_e)
            ]

            nombre = f"{caso}_{modo}_{politica}_rep{repeticion}"
            archivo = SALIDA / f"{nombre}.txt"

            try:
                proceso = subprocess.run(
                    comando,
                    cwd=RAIZ,
                    capture_output=True,
                    text=True,
                    timeout=120
                )
                stdout = proceso.stdout
                stderr = proceso.stderr
                codigo = proceso.returncode

            except subprocess.TimeoutExpired:
                stdout = ""
                stderr = "ERROR: tiempo limite excedido"
                codigo = -1

            texto = stdout + "\n" + stderr

            archivo.write_text(
                "COMANDO: " + " ".join(comando) + "\n"
                + f"CODIGO DE SALIDA: {codigo}\n\n"
                + stdout + "\n" + stderr,
                encoding="utf-8"
            )

            version = numero(texto, "Version final")
            doble = numero(texto, "Doble version final")
            inconsistencias = numero(texto, "Inconsistencias")
            violaciones = numero(texto, "Violaciones de exclusion")
            max_lectoras = numero(texto, "Maximo lectoras simultaneas")

            politica_ok = campo(texto, "Politica OK")
            evidencia = numero(texto, "Evidencia")
            correcto = campo(texto, "Correcto")

            fallos_recurso = numero(texto, "Fallos recurso ocupado")
            fallos_esperando = numero(texto, "Fallos escritoras esperando")
            fallos_cas = numero(texto, "Fallos CAS")

            invariantes_ok = (
                version == E * K
                and doble == 2 * E * K
                and inconsistencias == 0
                and violaciones == 0
            )

            if modo == "cond":
                politica_valida = (
                    politica_ok == "SI"
                    and evidencia is not None
                    and numero(texto, "Operaciones totales") == (L + E) * K
                )
            else:
                politica_valida = all(
                    valor is not None and valor >= 0
                    for valor in (
                        fallos_recurso,
                        fallos_esperando,
                        fallos_cas
                    )
                )

            aprobado = (
                codigo == 0
                and correcto == "SI"
                and invariantes_ok
                and politica_valida
            )

            resultados.append({
                "caso": caso,
                "modo": modo,
                "politica": politica,
                "repeticion": repeticion,
                "L": L,
                "E": E,
                "K": K,
                "dur_lectura_us": dur_l,
                "dur_escritura_us": dur_e,
                "version_final": version,
                "version_esperada": E * K,
                "doble_version_final": doble,
                "doble_esperada": 2 * E * K,
                "inconsistencias": inconsistencias,
                "violaciones_exclusion": violaciones,
                "max_lectoras": max_lectoras,
                "politica_ok": politica_ok,
                "evidencia": evidencia,
                "fallos_recurso": fallos_recurso,
                "fallos_escritoras_esperando": fallos_esperando,
                "fallos_cas": fallos_cas,
                "correcto": correcto,
                "aprobado": "SI" if aprobado else "NO",
                "codigo_salida": codigo,
                "archivo": archivo.name
            })

            estado = "OK" if aprobado else "FALLO"
            print(f"{nombre}: {estado}", flush=True)

# Resultados individuales: 100 filas
csv_individual = SALIDA / "resultados_E1.csv"

with csv_individual.open("w", newline="", encoding="utf-8") as f:
    escritor = csv.DictWriter(f, fieldnames=resultados[0].keys())
    escritor.writeheader()
    escritor.writerows(resultados)

# Resumen: una fila por caso y politica
resumen = []

for modo, politica in COMBINACIONES:
    for caso, *_ in CASOS:
        grupo = [
            r for r in resultados
            if r["caso"] == caso
            and r["modo"] == modo
            and r["politica"] == politica
        ]

        aprobadas = sum(r["aprobado"] == "SI" for r in grupo)

        resumen.append({
            "caso": caso,
            "modo": modo,
            "politica": politica,
            "correctas": aprobadas,
            "total": len(grupo),
            "evidencia_total": sum(r["evidencia"] or 0 for r in grupo),
            "fallos_recurso_total": sum(r["fallos_recurso"] or 0 for r in grupo),
            "fallos_esperando_total": sum(
                r["fallos_escritoras_esperando"] or 0 for r in grupo
            ),
            "fallos_cas_total": sum(r["fallos_cas"] or 0 for r in grupo)
        })

csv_resumen = SALIDA / "resumen_E1.csv"

with csv_resumen.open("w", newline="", encoding="utf-8") as f:
    escritor = csv.DictWriter(f, fieldnames=resumen[0].keys())
    escritor.writeheader()
    escritor.writerows(resumen)

total_ok = sum(r["aprobado"] == "SI" for r in resultados)

print("\n========== RESULTADO E1 ==========")
print(f"Ejecuciones correctas: {total_ok}/100")

print("\nResumen por politica:")
for modo, politica in COMBINACIONES:
    grupo = [
        r for r in resultados
        if r["modo"] == modo and r["politica"] == politica
    ]
    ok = sum(r["aprobado"] == "SI" for r in grupo)
    print(f"{modo} {politica}: {ok}/25")

print("\nArchivos generados:")
print("results/E1/resultados_E1.csv")
print("results/E1/resumen_E1.csv")
print("results/E1/ (100 salidas individuales)")

if total_ok != 100:
    print("\nATENCION: revisar las ejecuciones marcadas FALLO")
    raise SystemExit(1)
