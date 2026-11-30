#include "verificador.h"
#include <string>
#include <unordered_map>

//Namespace es para que el enum y el struct solo existan acá
namespace {
enum class EstadoHebra {Fuera, Pendiente, Activo};

struct InfoHebra {
    EstadoHebra estado = EstadoHebra::Fuera;
    Tipo tipo = Tipo::Lectora;
    long turno = -1;
};
}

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
    long contador_pedidos_fifo = 0;


    std::unordered_map<int, InfoHebra> estado_hebras;
    auto reportar_error = [&](std::size_t idx, const std::string& mensaje) {
        if (res.politica_ok) {
            res.politica_ok = false;
            res.indice_error = idx;
            res.detalle = mensaje;
        }
    };

    for (std::size_t i = 0; i < traza.size(); ++i) {
        const AnotacionTraza& ev  = traza[i];
        auto& info = estado_hebras[ev.hebra];

        if (ev.accion == Accion::Pide) {
            if (info.estado != EstadoHebra::Fuera) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                   " pidio sin haber salido de su operacion anterior");
            }
            if (politica == Politica::Fifo && ev.turno != contador_pedidos_fifo++) {
                reportar_error(i, "No se cumple orden consecutivo en turnos Politica FIFO");
            }
            if (politica != Politica::Fifo && ev.turno != -1) {
                reportar_error(i, "Turno distinto de -1 fuera de politica FIFO");
            }
            if (ev.tipo == Tipo::Lectora) {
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
            } else {
                escritores_pendientes++;
            }
            info.estado = EstadoHebra::Pendiente;
            info.tipo = ev.tipo;
            info.turno = ev.turno;

        } else if (ev.accion == Accion::Entra) {
            if (info.estado != EstadoHebra::Pendiente) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                   " hizo Entra sin tener solicitud pendiente");
            }
            if (info.tipo != ev.tipo) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                   " cambio de tipo en medio de Pide y Entra");
            }
            if (info.turno != ev.turno) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                  " cambio de turno en medio de Pide y Entra");
            }
            if (ev.tipo == Tipo::Lectora) {
                if (escritores_activos > 0) {
                    reportar_error(i, "Lector entro con escritor activo");
                }
                if (lectores_pendientes <= 0) {
                    reportar_error(i, "Lector entro sin lectores pendientes");
                }
                if (politica == Politica::Escritores && escritores_pendientes > 0) {
                    reportar_error(i, "Lector entro habiendo escritores pendientes en Politica Escritores");
                }
                if (politica == Politica::Fifo) {
                    if (ev.turno != contador_entradas_fifo) {
                        reportar_error(i, "No se cumplio el orden FIFO, se esperaba turno " +
                                           std::to_string(contador_entradas_fifo) + " y entro turno " +
                                           std::to_string(ev.turno));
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
            } else {
                if (lectores_activos > 0 || escritores_activos > 0) {
                    reportar_error(i, "Escritor entro habiendo otros lectores o escritores activos");
                }
                if (escritores_pendientes <= 0) {
                    reportar_error(i, "Escritor entro sin escritores pendientes");
                }
                if (politica == Politica::Lectores && lectores_pendientes > 0) {
                    reportar_error(i, "Escritor entro habiendo lectores pendientes en Politica Lectores");
                }
                if (politica == Politica::Fifo) {
                    if (ev.turno != contador_entradas_fifo) {
                        reportar_error(i, "No se cumplio el orden FIFO, se esperaba " +
                                           std::to_string(contador_entradas_fifo) + " y entro " +
                                           std::to_string(ev.turno));
                    }
                    contador_entradas_fifo++;
                }
                escritores_pendientes--;
                escritores_activos++;
            }
            info.estado = EstadoHebra::Activo;

        } else if (ev.accion == Accion::Sale) {
            if (info.estado != EstadoHebra::Activo) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                  " hizo Sale sin haber hecho Entra anteriormente");
            }
            if (info.tipo != ev.tipo) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                  " cambio de tipo en medio de Entra y Sale");
            }
            if (info.turno != ev.turno) {
                reportar_error(i, "La hebra " + std::to_string(ev.hebra) +
                                  " cambio de turno en medio de Entra y Sale");
            }
            if (ev.tipo == Tipo::Lectora) {
                if (lectores_activos <= 0) {
                    reportar_error(i, "Lector salio sin haber lectores activos");
                }
                lectores_activos--;
            } else {
                if (escritores_activos <= 0) {
                    reportar_error(i, "Escritor salio sin haber escritores activos");
                }
                escritores_activos--;
            }
            info.estado = EstadoHebra::Fuera;
            info.turno = -1;
        }
    } 
    if (lectores_activos != 0 || escritores_activos != 0 ||
        lectores_pendientes != 0 || escritores_pendientes != 0) {
            reportar_error(traza.size(), "Quedaron hebras activas o pendientes al finalizar la traza");
    }
    return res;
}
