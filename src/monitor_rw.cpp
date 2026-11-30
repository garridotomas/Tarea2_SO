#include "monitor_rw.h"
#include <stdexcept>

namespace {
    thread_local long turno_hebra = -1;
}

MonitorRW::MonitorRW(Politica p, bool habilitar_traza)
    : politica(p), registrar_traza(habilitar_traza) {

    if (p != Politica::Lectores && p != Politica::Escritores && p != Politica::Fifo) {
        throw std::invalid_argument("Politica de monitor invalida");
    }
}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (registrar_traza) {
        traza.push_back({id_hebra, tipo, accion, turno});
    }
}

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Lectores) {
        turno_hebra = -1;
        anotar(Tipo::Lectora, Accion::Pide, -1);
        lectores_esperando++;
        cv_lectores.wait(lock, [&]() {return !escritor_activo;});
        lectores_esperando--;
        lectores_activos++;
        anotar(Tipo::Lectora, Accion::Entra, -1);

    } else if (politica == Politica::Escritores) {
        turno_hebra = -1;
        anotar(Tipo::Lectora, Accion::Pide, -1);
        lectores_esperando++;
        cv_lectores.wait(lock, [&] {return !escritor_activo && escritores_esperando == 0;});
        lectores_esperando--;
        lectores_activos++;
        anotar(Tipo::Lectora, Accion::Entra, -1);

    } else if (politica == Politica::Fifo) {
        long turno = siguiente_turno++;
        turno_hebra = turno;
        anotar(Tipo::Lectora, Accion::Pide, turno);
        cv_fifo.wait(lock, [&] {return turno == turno_actual && !escritor_activo;});
        lectores_activos++;
        turno_actual++;
        anotar(Tipo::Lectora, Accion::Entra, turno);
        cv_fifo.notify_all();
    }
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lock(m);
    lectores_activos--;
    anotar(Tipo::Lectora, Accion::Sale, turno_hebra);
    turno_hebra = -1;

    if (politica == Politica::Fifo) {
        if (lectores_activos == 0) {
            cv_fifo.notify_all();
        }
    } else {
        if (lectores_activos == 0 && escritores_esperando > 0) {
            cv_escritores.notify_one();
        }
    }
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Lectores) {
        turno_hebra = -1;
        anotar(Tipo::Escritora, Accion::Pide, -1);
        escritores_esperando++;
        cv_escritores.wait(lock, [&] {
            return !escritor_activo && lectores_activos == 0 && lectores_esperando == 0;
        });
        escritores_esperando--;
        escritor_activo = true;
        anotar(Tipo::Escritora, Accion::Entra, -1);

    } else if(politica == Politica::Escritores) {
        turno_hebra = -1;
        anotar(Tipo::Escritora, Accion::Pide, -1);
        escritores_esperando++;
        cv_escritores.wait(lock, [&] {
            return !escritor_activo && lectores_activos == 0;
        });
        escritores_esperando--;
        escritor_activo = true;
        anotar(Tipo::Escritora, Accion::Entra, -1);

    } else if (politica == Politica::Fifo) {
        long turno = siguiente_turno++;
        turno_hebra = turno;
        anotar(Tipo::Escritora, Accion::Pide, turno);
        cv_fifo.wait(lock, [&] {
            return turno == turno_actual && !escritor_activo && lectores_activos == 0;
        });
        escritor_activo = true;
        turno_actual++;
        anotar(Tipo::Escritora, Accion::Entra, turno);
    }
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lock(m);
    escritor_activo = false;
    anotar(Tipo::Escritora, Accion::Sale, turno_hebra);
    turno_hebra = -1;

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
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lock(m);
    return traza;
}
