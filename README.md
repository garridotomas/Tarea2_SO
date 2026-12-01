Tarea 2 de Sistemas Operativos 2026
Lectores y escritores con monitores y operaciones atómicas

Compilación
-----------
En Linux o WSL, se requiere GNU Make y g++ con soporte para C++17.
Desde la raíz del repositorio, ejecuta:

    make

El ejecutable se genera como ./rw. En VS Code, ejecuta make desde la
terminal integrada abierta en la raíz del repositorio.

Pruebas independientes de los componentes:

    make test-monitor
    make test-atomico

Uso
---
    ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

    cond     Monitor con mutex y variables de condición. Admite las
             políticas lectores, escritores y fifo.
    atomic   Control con una palabra atómica de 64 bits y CAS. Admite
             únicamente la política escritores.

L y E son los números de hebras lectoras y escritoras. Ambos deben ser
positivos y sumar como máximo 1000. K es el número de operaciones por
hebra y debe ser positivo. Las duraciones se expresan en microsegundos
y pueden ser cero. Usa valores para los que 2*E*K y (L+E)*K quepan en
un long. La versión actual no rechaza todos los desbordamientos de entrada.

    ./rw cond lectores 6 2 100 200 500
    ./rw cond escritores 6 2 100 200 500
    ./rw cond fifo 6 2 100 200 500
    ./rw atomic escritores 6 2 100 200 500
    ./rw cond escritores 6 2 100 200 500 notraza

El modo cond registra y verifica la traza por defecto. El argumento
notraza la desactiva para las mediciones de E2. El modo atomic informa
reintentos por recurso ocupado, escritoras en espera y fallos de CAS.

El resumen muestra la versión final del registro y su doble, las
inconsistencias, las violaciones de exclusión, el máximo de lectoras
simultáneas, el tiempo de pared, el tiempo de CPU y la espera promedio
y máxima de lectoras y escritoras. Se espera una versión final de E*K,
un doble de 2*E*K y cero inconsistencias y violaciones de exclusión.
Una ejecución satisfactoria termina con "Correcto: SI". En cond con
traza también debe aparecer "Politica OK: SI". Una evidencia de cero
indica que el caso de prioridad o concurrencia medido no se observó en
esa corrida.

Reproducción de E1
------------------
Después de compilar, ejecuta este bloque en Bash desde la raíz del
repositorio. Prueba las tres políticas de cond y la política de escritores
en atomic, con cinco corridas por variante y configuración.

    (
        set -e
        mkdir -p results/e1
        casos=("1 1 20 500 500" "6 2 100 200 500" "2 6 100 500 200"
               "8 8 100 0 0" "8 1 200 1000 100")
        variantes=(cond:lectores cond:escritores cond:fifo atomic:escritores)
        caso=0
        for parametros in "${casos[@]}"; do
            read -r L E K dur_lec dur_esc <<< "$parametros"
            caso=$((caso + 1))
            for variante in "${variantes[@]}"; do
                modo=${variante%%:*}
                politica=${variante#*:}
                for repeticion in {1..5}; do
                    salida="results/e1/caso${caso}_${modo}_${politica}_r${repeticion}.txt"
                    ./rw "$modo" "$politica" "$L" "$E" "$K" "$dur_lec" "$dur_esc" \
                        > "$salida"
                done
            done
        done
    )

Se guardan 100 resúmenes en results/e1. En modo cond se registra y verifica
la traza en memoria. Los fragmentos de eventos del anexo se preparan aparte.

Reproducción de E2
------------------
Desde la raíz del repositorio, con Python 3.9 o posterior:

```sh
make
python3 scripts/ejecutar_e2.py
```

El script usa la biblioteca estándar de Python. Ejecuta cond y atomic
con prioridad de escritores y notraza. Realiza cinco corridas por modo
y configuración, con K=10000 en el caso sin pausas. Al repetir E2, el
script reemplaza ambos CSV.

- [Mediciones individuales](results/e2/mediciones.csv) con las 50 corridas.
- [Promedios](results/e2/promedios.csv) con una fila por caso y modo.
- [Metodología y análisis](results/README.md#e2-costo-de-sincronización),
  con el entorno de medición y la comparación entre ambos modos.
