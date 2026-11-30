#pragma once
#include "control_rw.h"
#include "tipos.h"
#include <condition_variable>
#include <mutex>
#include <vector>

// Monitor comun para las politicas de lectores y escritores.
class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(
        Politica p, bool habilitar_traza = true);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    std::vector<AnotacionTraza> obtener_traza();

private:
    std::condition_variable cv_lectores;
    std::condition_variable cv_escritores;
    std::condition_variable cv_fifo;

    int lectores_activos = 0;
    int escritores_esperando = 0;
    int lectores_esperando = 0;
    bool escritor_activo = false;

    //Para política C
    long siguiente_turno = 0;
    long turno_actual = 0;

    void anotar(Tipo tipo, Accion accion, long turno = -1);

    Politica politica;
    bool registrar_traza;
    std::mutex m;
    std::vector<AnotacionTraza> traza;
<<<<<<< HEAD
=======

    // Todo este estado se consulta y modifica con m adquirido.
    std::condition_variable cambio_estado;
    int lectoras_activas = 0;
    int lectoras_esperando = 0;
    int escritoras_esperando = 0;
    bool escritora_activa = false;

    // Solo se llama con m adquirido; FIFO agregara sus propios turnos.
    void anotar(Tipo tipo, Accion accion);
>>>>>>> f98345f8876a2c5af7024d4cafcb4b3cc45bd409
};
