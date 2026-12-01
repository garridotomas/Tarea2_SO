from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

raiz = Path(__file__).resolve().parent.parent
origen = (raiz / "src/rw.cpp").read_text()
destino = raiz / "results/E1"
destino.mkdir(parents=True, exist_ok=True)

marca = "monitor->obtener_traza();"

impresion = r'''
            for (std::size_t i = 0; i < traza.size(); ++i) {
                const auto &e = traza[i];
                std::cout
                    << "TRAZA " << i
                    << " | hebra=" << e.hebra
                    << " | tipo=" << (e.tipo == Tipo::Lectora ? "L" : "E")
                    << " | accion="
                    << (e.accion == Accion::Pide ? "Pide" :
                        e.accion == Accion::Entra ? "Entra" : "Sale")
                    << " | turno=" << e.turno << '\n';
            }
'''

if origen.count(marca) != 1:
    raise SystemExit("ERROR: revisar el punto de insercion en rw.cpp")

codigo = origen.replace(marca, marca + "\n" + impresion, 1)

casos = [
    ("lectores", ["cond", "lectores", "8", "1", "200", "1000", "100"]),
    ("escritores", ["cond", "escritores", "2", "6", "100", "500", "200"]),
    ("fifo", ["cond", "fifo", "6", "2", "100", "200", "500"]),
]

with TemporaryDirectory() as temporal:
    fuente = Path(temporal) / "rw_trazas.cpp"
    ejecutable = Path(temporal) / "rw_trazas"
    fuente.write_text(codigo)

    compilacion = [
        "g++", "-std=c++17", "-O2", "-Wall", "-Wextra",
        "-pthread", "-Iinclude", str(fuente),
        "src/comunes.cpp", "src/monitor_rw.cpp",
        "src/control_atomico_rw.cpp", "src/verificador.cpp",
        "-o", str(ejecutable)
    ]

    subprocess.run(compilacion, cwd=raiz, check=True)

    for nombre, parametros in casos:
        proceso = subprocess.run(
            [str(ejecutable), *parametros],
            cwd=raiz, capture_output=True, text=True,
            timeout=120
        )

        archivo = destino / f"traza_{nombre}.txt"
        archivo.write_text(proceso.stdout + proceso.stderr)

        correcto = (
            proceso.returncode == 0
            and "Politica OK: SI" in proceso.stdout
            and "Correcto: SI" in proceso.stdout
        )

        print(f"{nombre}: {'OK' if correcto else 'FALLO'}")

        if not correcto:
            raise SystemExit(f"Revisar {archivo}")

print("Tres trazas generadas correctamente.")
