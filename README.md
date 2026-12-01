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

Reproducción de E1 y E2
----------------------
Después de compilar, copia este bloque en Bash desde la raíz del
repositorio. E1 ejecuta las cuatro variantes con traza en modo cond.
E2 compara cond y atomic con prioridad de escritores y el argumento
notraza. Para el caso sin pausas, E2 usa K=10000.

    (
        set -e
        mkdir -p results/e1 results/e2
        casos=("1 1 20 500 500" "6 2 100 200 500" "2 6 100 500 200"
               "8 8 100 0 0" "8 1 200 1000 100")
        for fase in e1 e2; do
            if [ "$fase" = e1 ]; then
                variantes=(cond:lectores cond:escritores cond:fifo atomic:escritores)
                opciones=()
            else
                variantes=(cond:escritores atomic:escritores)
                opciones=(notraza)
            fi
            caso=0
            for parametros in "${casos[@]}"; do
                read -r L E K dur_lec dur_esc <<< "$parametros"
                caso=$((caso + 1))
                if [ "$fase" = e2 ] && [ "$caso" -eq 4 ]; then
                    K=10000
                fi
                for variante in "${variantes[@]}"; do
                    modo=${variante%%:*}
                    politica=${variante#*:}
                    for repeticion in {1..5}; do
                        salida="results/$fase/caso${caso}_${modo}_${politica}_r${repeticion}.txt"
                        ./rw "$modo" "$politica" "$L" "$E" "$K" "$dur_lec" "$dur_esc" \
                            "${opciones[@]}" > "$salida"
                    done
                done
            done
        done
    )

Se generan 100 archivos en results/e1 y 50 en results/e2. Si vuelves
a ejecutar el bloque, se reemplazan esos archivos. Para el informe, agrupa los
resultados E2 por caso y modo y calcula los promedios de las cinco
corridas. El ejecutable verifica la traza en memoria y muestra un
resumen. Los fragmentos de eventos para el anexo se preparan aparte.
