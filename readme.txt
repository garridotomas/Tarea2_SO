Tarea 2 - Sistemas Operativos 2026  
Lectores y escritores

COMPILACION

Desde la raiz del proyecto ejecutar:

make

Esto genera el ejecutable:

./rw


FORMA DE USO

./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]


PARAMETROS

modo:
- cond: implementacion con mutex y variables de condicion.
- atomic: implementacion con operaciones atomicas y CAS.

politica:
- lectores
- escritores
- fifo

L:
Cantidad de hebras lectoras.

E:
Cantidad de hebras escritoras.

K:
Cantidad de operaciones que realiza cada hebra.

dur_lec_us:
Duracion simulada de cada lectura en microsegundos.

dur_esc_us:
Duracion simulada de cada escritura en microsegundos.

notraza:
Parametro opcional que desactiva la traza para mediciones.


COMBINACIONES VALIDAS

./rw cond lectores ...
./rw cond escritores ...
./rw cond fifo ...
./rw atomic escritores ...

El modo atomic solo implementa la politica de prioridad de escritores.


EJEMPLOS

./rw cond lectores 6 2 100 200 500

./rw cond escritores 6 2 100 200 500

./rw cond fifo 6 2 100 200 500

./rw atomic escritores 6 2 100 200 500

./rw cond escritores 6 2 100 200 500 notraza


LIMPIEZA

Para eliminar los archivos generados por la compilacion:

make clean
