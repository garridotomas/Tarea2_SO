from pathlib import Path
import re

base = Path("results/E1")
patron = re.compile(
    r"^TRAZA (\d+) \| hebra=(\d+) \| tipo=([LE])"
    r" \| accion=(Pide|Entra|Sale) \| turno=(-?\d+)$"
)

def cargar(nombre):
    eventos = []
    for linea in (base / f"traza_{nombre}.txt").read_text().splitlines():
        m = patron.match(linea)
        if m:
            n, hebra, tipo, accion, turno = m.groups()
            eventos.append({
                "n": int(n), "hebra": int(hebra),
                "tipo": tipo, "accion": accion,
                "turno": int(turno), "texto": linea
            })
    if not eventos:
        raise SystemExit(f"Sin eventos en traza_{nombre}.txt")
    return eventos

def siguiente(eventos, desde, tipo, hebra, accion):
    return next(
        (e for e in eventos if
         e["n"] > desde and e["tipo"] == tipo
         and e["hebra"] == hebra and e["accion"] == accion),
        None
    )

def fragmento_lectores(eventos):
    pendientes = {}
    solicitudes = {}

    for e in eventos:
        if e["tipo"] == "E" and e["accion"] == "Pide":
            pendientes[e["hebra"]] = e
        elif e["tipo"] == "E" and e["accion"] == "Entra":
            pendientes.pop(e["hebra"], None)
        elif e["tipo"] == "L" and e["accion"] == "Pide":
            solicitudes[e["hebra"]] = e
        elif e["tipo"] == "L" and e["accion"] == "Entra" and pendientes:
            escritor = min(pendientes.values(), key=lambda x: x["n"])
            return [escritor, solicitudes[e["hebra"]], e]

    raise SystemExit("No se encontro evidencia de prioridad de lectores")

def fragmento_escritores(eventos):
    pendientes = {}

    for e in eventos:
        if e["tipo"] == "E" and e["accion"] == "Pide":
            pendientes[e["hebra"]] = e
        elif e["tipo"] == "E" and e["accion"] == "Entra":
            pendientes.pop(e["hebra"], None)
        elif e["tipo"] == "L" and e["accion"] == "Pide" and pendientes:
            escritor = min(pendientes.values(), key=lambda x: x["n"])

            entrada_e = siguiente(
                eventos, e["n"], "E", escritor["hebra"], "Entra"
            )
            salida_e = (
                siguiente(eventos, entrada_e["n"],
                          "E", escritor["hebra"], "Sale")
                if entrada_e else None
            )
            entrada_l = siguiente(
                eventos, e["n"], "L", e["hebra"], "Entra"
            )

            if entrada_e and salida_e and entrada_l:
                if salida_e["n"] < entrada_l["n"]:
                    return [escritor, e, entrada_e, salida_e, entrada_l]

    raise SystemExit("No se encontro evidencia de prioridad de escritores")

def fragmento_fifo(eventos):
    solicitudes = {}
    activos = {}

    for e in eventos:
        if e["tipo"] != "L":
            continue

        if e["accion"] == "Pide":
            solicitudes[e["hebra"]] = e

        elif e["accion"] == "Entra":
            if activos:
                anterior = next(iter(activos.values()))
                return [
                    anterior[0], anterior[1],
                    solicitudes[e["hebra"]], e
                ]
            activos[e["hebra"]] = (solicitudes[e["hebra"]], e)

        elif e["accion"] == "Sale":
            activos.pop(e["hebra"], None)

    raise SystemExit("No se encontro concurrencia de lectoras FIFO")

selecciones = [
    ("PRIORIDAD DE LECTORES",
     fragmento_lectores(cargar("lectores"))),
    ("PRIORIDAD DE ESCRITORES",
     fragmento_escritores(cargar("escritores"))),
    ("FIFO", fragmento_fifo(cargar("fifo")))
]

lineas = [
    "FRAGMENTOS REALES DE TRAZAS E1",
    "Eventos seleccionados y ordenados por indice.",
    "Los eventos intermedios pueden estar omitidos.",
    ""
]

for titulo, eventos in selecciones:
    lineas.append("=== " + titulo + " ===")
    for e in sorted(eventos, key=lambda x: x["n"]):
        lineas.append(e["texto"])
    lineas.append("")

archivo = base / "fragmentos_trazas_E1.txt"
archivo.write_text("\n".join(lineas) + "\n")

print(archivo.read_text())
