#include "verificador.h"
#include <string>

ResultadoVerificacion verificar_traza(
    const std::vector<AnotacionTraza>& traza,
    Politica politica) {
    
    ResultadoVerificacion res{};
    res.politica_ok = true;
    res.evidencia = 0;

    int lectores_activos = 0;
    int lectores_pendientes = 0;
    int escritores_activos = 0;
    int escritores_pendientes = 0;
    long contador_entradas_fifo = 0;

    auto reportar_error = [&](std::size_t idx, const std::string& mensaje) {
        if (res.politica_ok) {
            res.politica_ok = false;
            res.indice_error = idx;
            res.detalle = mensaje;
        }
    };

    for (size_t i = 0; i < traza.size(); ++i) {
        const AnotacionTraza& ev  = traza[i];

        if (ev.tipo == Tipo::Lectora) {
            if (ev.accion == Accion::Pide) {
                if (politica == Politica::Escritores && escritores_pendientes > 0) {
                    res.evidencia++;
                }

                if (politica == Politica::Lectores && escritores_activos == 0) {
                    if (i + 1 >= traza.size() ||
                        traza[i + 1].hebra != ev.hebra ||
                        traza[i + 1].tipo != Tipo::Lectora ||
                        traza[i + 1].accion != Accion::Entra) {
                        reportar_error(i, "Lector pidio sin escritor activo y siguiente anotacion no fue 'Entra'");
                    }
                }

                lectores_pendientes++;

            } else if (ev.accion == Accion::Entra) {
                if (escritores_activos > 0) {
                    reportar_error(i, "Lector entro con escritor activo");
                }
                if (lectores_pendientes <= 0) {
                    reportar_error(i, "Lector entro sin pedir anteriormente");
                }
                if (politica == Politica::Escritores && escritores_pendientes > 0) {
                    reportar_error(i, "Lector entro teniendo escritores pendientes en Politica Escritores");
                }
                if (politica == Politica::Fifo) {
                    if (ev.turno != contador_entradas_fifo) {
                        reportar_error(i, "Lector no espero su turno en Politica FIFO: se esperaba" +
                                          std::to_string(contador_entradas_fifo) + 
                                          "y entro turno " + std::to_string(ev.turno));
                    }
                    contador_entradas_fifo++;
                }

                if (politica == Politica::Lectores && escritores_pendientes > 0) {
                res.evidencia++;
                }
                if (politica == Politica::Fifo && lectores_activos > 0) {
                    res.evidencia++;
                }

                lectores_pendientes--;
                lectores_activos++;

            } else if (ev.accion == Accion::Sale) {
                if (lectores_activos <= 0) {
                    reportar_error(i, "Lector salio sin estar activo");
                }
                lectores_activos--;
            } 
        } else if (ev.tipo == Tipo::Escritora) {
            if (ev.accion == Accion::Pide) {
                escritores_pendientes++;

            } else if(ev.accion == Accion::Entra) {
                if (lectores_activos > 0 || escritores_activos > 0) {
                    reportar_error(i, "Escritor entro habiendo lectores o escritores activos");
                }
                if (escritores_pendientes <= 0) {
                    reportar_error(i, "Escritor entro sin pedir anteriormente");
                }
                if (politica == Politica::Lectores && lectores_pendientes > 0) {
                    reportar_error(i, "Escritor entro habiendo lectores pendientes en Politica Lectores");
                }
                if (politica == Politica::Fifo) {
                    if (ev.turno != contador_entradas_fifo) {
                        reportar_error(i, "Escritor no espero su turno en Politica FIFO: se esperaba " +
                                           std::to_string(contador_entradas_fifo) +
                                           "y entro turno " + std::to_string(ev.turno));
                    }
                    contador_entradas_fifo++;
                }

                escritores_pendientes--;
                escritores_activos++;

            } else if (ev.accion == Accion::Sale) {
                if (escritores_activos <= 0) {
                    reportar_error(i, "Escritor salio sin estar activo");
                }
                escritores_activos--;
            }
        }
    }
    if (lectores_activos != 0 || escritores_activos != 0 ||
        lectores_pendientes != 0 || escritores_pendientes != 0) {
            reportar_error(traza.size(), "Quedaron hebras activas o pendientes al finalizar la traza");
    }
    return res;
}
