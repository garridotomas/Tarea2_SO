#include "monitor_rw.h"
#include <stdexcept>

MonitorRW::MonitorRW(Politica p, bool habilitar_traza)
    : politica(p), registrar_traza(habilitar_traza) {
    // Evita ejecutar FIFO accidentalmente como otra politica.
    if (p == Politica::Fifo) {
        throw std::logic_error("Pendiente: politica FIFO de MonitorRW");
    }
    if (p != Politica::Lectores && p != Politica::Escritores) {
        throw std::invalid_argument("Politica de monitor invalida");
    }
}

void MonitorRW::anotar(Tipo tipo, Accion accion) {
    if (registrar_traza) {
        traza.push_back({id_hebra, tipo, accion, -1});
    }
}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (registrar_traza) {
        traza.push_back(AnotacionTraza{id_hebra, tipo, accion, turno});
    }
}

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lock(m);
<<<<<<< HEAD

    if (politica == Politica::Lectores) {
        anotar(Tipo::Lectora, Accion::Pide, -1);
        lectores_esperando++;
        cv_lectores.wait(lock, [&]() {return !escritor_activo;});
        lectores_esperando--;
        lectores_activos++;
        anotar(Tipo::Lectora, Accion::Entra, -1);

    } else if (politica == Politica::Escritores) {
        anotar(Tipo::Lectora, Accion::Pide, -1);
        lectores_esperando++;
        cv_lectores.wait(lock, [&] {return !escritor_activo && escritores_esperando == 0;});
        lectores_esperando--;
        lectores_activos++;
        anotar(Tipo::Lectora, Accion::Entra, -1);

    } else if (politica == Politica::Fifo) {
        long turno = siguiente_turno++;
        anotar(Tipo::Lectora, Accion::Pide, turno);
        cv_fifo.wait(lock, [&] {return turno == turno_actual && !escritor_activo;});
        lectores_activos++;
        turno_actual++;
        anotar(Tipo::Lectora, Accion::Entra, turno);
        cv_fifo.notify_all();
    }
=======
    ++lectoras_esperando;
    anotar(Tipo::Lectora, Accion::Pide);

    // wait libera m mientras espera y lo recupera antes de continuar.
    cambio_estado.wait(lock, [this] {
        return !escritora_activa
            && (politica == Politica::Lectores || escritoras_esperando == 0);
    });

    --lectoras_esperando;
    ++lectoras_activas;
    anotar(Tipo::Lectora, Accion::Entra);
    // Al retornar se libera m, pero la lectora conserva su permiso.
>>>>>>> f98345f8876a2c5af7024d4cafcb4b3cc45bd409
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lock(m);
<<<<<<< HEAD
    lectores_activos--;
    anotar(Tipo::Lectora, Accion::Sale, -1);

    if (politica == Politica::Fifo) {
        if (lectores_activos == 0) {
            cv_fifo.notify_all();
        }
    } else {
        if (lectores_activos == 0 && escritores_esperando > 0) {
            cv_escritores.notify_one();
        }
=======
    --lectoras_activas;
    anotar(Tipo::Lectora, Accion::Sale);

    // La ultima lectora puede habilitar a una escritora.
    if (lectoras_activas == 0) {
        cambio_estado.notify_all();
>>>>>>> f98345f8876a2c5af7024d4cafcb4b3cc45bd409
    }
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lock(m);
<<<<<<< HEAD

    if (politica == Politica::Lectores) {
        anotar(Tipo::Escritora, Accion::Pide, -1);
        escritores_esperando++;
        cv_escritores.wait(lock, [&] {
            return !escritor_activo && lectores_activos == 0 && lectores_esperando == 0;
        });
        escritores_esperando--;
        escritor_activo == true;
        anotar(Tipo::Escritora, Accion::Entra, -1);
    } else if(politica == Politica::Escritores) {
        anotar(Tipo::Escritora, Accion::Pide, -1);
        escritores_esperando++;
        cv_escritores.wait(lock, [&] {
            return !escritor_activo && lectores_activos == 0;
        });
        escritores_esperando--;
        escritor_activo == true;
        anotar(Tipo::Escritora, Accion::Entra, -1);

    } else if (politica == Politica::Fifo) {
        long turno = siguiente_turno++;
        anotar(Tipo::Escritora, Accion::Pide, -1);
        cv_fifo.wait(lock, [&] {
            return turno == turno_actual && !escritor_activo && lectores_activos == 0;
        });
        escritor_activo = true;
        turno_actual++;
        anotar(Tipo::Escritora, Accion::Entra, turno);
    }
=======
    // Se cuenta antes de esperar para bloquear nuevas lectoras en R4.
    ++escritoras_esperando;
    anotar(Tipo::Escritora, Accion::Pide);

    cambio_estado.wait(lock, [this] {
        return !escritora_activa && lectoras_activas == 0
            && (politica == Politica::Escritores || lectoras_esperando == 0);
    });

    --escritoras_esperando;
    escritora_activa = true;
    anotar(Tipo::Escritora, Accion::Entra);
>>>>>>> f98345f8876a2c5af7024d4cafcb4b3cc45bd409
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lock(m);
<<<<<<< HEAD
    escritor_activo == false;
    anotar(Tipo::Escritora, Accion::Sale, -1);

    if (politica == Politica::Fifo) {
        cv_fifo.notify_all();
    } else if (politica == Politica::Lectores) {
        if (lectores_esperando > 0) {
            cv_lectores.notify_all();
        } else if (escritores_esperando > 0) {
            cv_escritores.notify_one();
        }
    } else if (politica == Politica::Escritores) {
        if (escritores_esperando > 0) {
            cv_escritores.notify_one();
        } else if (lectores_esperando > 0) {
            cv_lectores.notify_all();
        }
    }
=======
    escritora_activa = false;
    anotar(Tipo::Escritora, Accion::Sale);

    // Cada hebra despertada vuelve a comprobar su condicion bajo m.
    cambio_estado.notify_all();
>>>>>>> f98345f8876a2c5af7024d4cafcb4b3cc45bd409
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lock(m);
    return traza;
}
