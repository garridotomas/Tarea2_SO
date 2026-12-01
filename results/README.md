# Resultados experimentales

## E1. Corrección

Guardar en `e1/` los resultados de las cuatro variantes: monitor con lectores,
escritores y FIFO, y versión atómica con escritores. Ejecutar las cinco
configuraciones del enunciado al menos cinco veces por variante: 100 ejecuciones.
Conservar invariantes, verificación de políticas, evidencia y reintentos según modo.
Los fragmentos de traza para el informe van en `docs/trazas/`.

## E2. Costo de sincronización

Para repetir el experimento en Linux o WSL, ejecutar desde la raíz del repositorio:

```sh
make
python3 scripts/ejecutar_e2.py
```

El script usa Python 3.9 o posterior y la biblioteca estándar. Ejecuta
`./rw <modo> escritores <L> <E> <K> <dur_lec_us> <dur_esc_us> notraza` con las
cinco configuraciones del enunciado y cinco repeticiones por modo. Las corridas
son secuenciales y el orden de los modos se alterna entre repeticiones. Cada
corrida verifica el valor del registro, las inconsistencias, la exclusión y el
resultado global. Al terminar, el script escribe o reemplaza los dos CSV:

- [Mediciones individuales](e2/mediciones.csv) con 50 corridas.
- [Promedios por configuración y modo](e2/promedios.csv) con 10 filas.
  Cada espera máxima y cada máximo de lectoras simultáneas se calcula por
  corrida. El CSV de promedios contiene la media de esos cinco máximos.
  Los campos de reintentos quedan vacíos para `cond` porque solo los mide `atomic`.

El programa mide el tiempo de pared con `steady_clock` y el tiempo de CPU del
proceso con `CLOCK_PROCESS_CPUTIME_ID`, desde antes de crear las hebras hasta
después de todos los `join()`. Cada espera se mide desde justo antes de
`entrar_*` hasta que retorna. Pared y CPU se informan en segundos en los CSV y
las esperas se informan en microsegundos.

### Entorno de medición

Corridas del 1 de diciembre de 2026. Se compiló el código del commit
`04aa439` con g++ 13.3.0 y las opciones del Makefile (`-std=c++17 -O2 -pthread`).
Equipo con Intel Core i5-11400H, 6 núcleos y 12 CPUs lógicas disponibles,
Ubuntu 24.04.1 LTS x86-64, kernel 7.0.0-31-generic y Python 3.12.3.

| Caso | L | E | K | Lectura (µs) | Escritura (µs) | Pared cond (ms) | Pared atomic (ms) | CPU cond (ms) | CPU atomic (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 1 | 1 | 20 | 500 | 500 | 22,737 | 22,546 | 0,986 | 16,059 |
| 2 | 6 | 2 | 100 | 200 | 500 | 140,405 | 140,838 | 14,364 | 790,499 |
| 3 | 2 | 6 | 100 | 500 | 200 | 207,527 | 209,336 | 11,086 | 948,597 |
| 4 | 8 | 8 | 10000 | 0 | 0 | 126,784 | 18,120 | 474,873 | 157,890 |
| 5 | 8 | 1 | 200 | 1000 | 100 | 266,724 | 322,968 | 27,961 | 907,468 |

### Análisis

- **Con pausas.** En los casos 1 a 3 los tiempos de pared fueron cercanos, pero
  `atomic` consumió entre 16 y 86 veces la CPU de `cond`. El monitor bloquea a
  las hebras con una variable de condición. En `atomic`, las hebras vuelven a
  consultar el estado y pueden ceder la CPU con `yield()`. En el caso 3, con seis
  escritoras, hubo en promedio 2,62 millones de reintentos por recurso ocupado.
  La espera media de una escritora fue de 1066 µs en `atomic` y 635 µs en `cond`.
- **Sin pausas.** En el caso 4, con 160 000 operaciones, `atomic` terminó unas
  siete veces más rápido y consumió aproximadamente un tercio de la CPU del
  monitor. La espera media bajó de 11,68 a 1,40 µs para lectoras y de 9,17 a
  0,74 µs para escritoras. La sección crítica corta reduce la duración de muchas
  esperas. Con esta carga, el resultado es compatible con que el costo de
  bloquear y despertar hebras pese más que el de reintentar por CAS, aunque el
  experimento no mide esos costos por separado. Hubo unos 104 622 fallos de
  CAS por corrida en promedio, señal de contención sobre la palabra atómica.
- **Lecturas largas.** En el caso 5, `atomic` promedió 1,44 millones de
  reintentos de lectoras por escritoras pendientes. Ambos modos alcanzaron un
  máximo de ocho lectoras simultáneas. La espera media de lectura en
  `atomic` fue de 504 µs frente a 251 µs en `cond`.
- **Alcance.** El tiempo de CPU del proceso suma el trabajo de todas las
  hebras, incluida la instrumentación, y puede superar el tiempo de pared.
  Los tiempos dependen del equipo y del planificador. Las cinco repeticiones
  permiten comparar estas cargas. La equidad y la ausencia de inanición
  requieren analizar las reglas de admisión y el progreso.
