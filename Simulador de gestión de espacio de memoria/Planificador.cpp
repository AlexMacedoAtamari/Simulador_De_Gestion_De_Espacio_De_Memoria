#include "Planificador.h"

namespace {
// Desempate común: menor llegada y, si persiste, menor id (orden de creación).
bool antes(const Proceso& a, const Proceso& b) {
    if (a.llegada != b.llegada) return a.llegada < b.llegada;
    return a.id < b.id;
}
}

int FCFS::elegir(const std::vector<Proceso>& procs, const std::vector<int>& listos,
                 int actual, int) const {
    if (actual != -1) return actual;                    // no expulsiva
    int mejor = -1;
    for (int id : listos)
        if (mejor == -1 || antes(procs[id], procs[mejor])) mejor = id;
    return mejor;
}

int SPN::elegir(const std::vector<Proceso>& procs, const std::vector<int>& listos,
                int actual, int) const {
    if (actual != -1) return actual;                    // no expulsiva
    int mejor = -1;
    for (int id : listos) {
        if (mejor == -1) { mejor = id; continue; }
        const Proceso& c = procs[id];
        const Proceso& m = procs[mejor];
        if (c.rafaga < m.rafaga || (c.rafaga == m.rafaga && antes(c, m))) mejor = id;
    }
    return mejor;
}

int SRTF::elegir(const std::vector<Proceso>& procs, const std::vector<int>& listos,
                 int actual, int) const {
    int mejor = actual;                                  // el actual parte con ventaja en empates
    for (int id : listos) {
        if (mejor == -1) { mejor = id; continue; }
        const Proceso& c = procs[id];
        const Proceso& m = procs[mejor];
        if (c.restante < m.restante) mejor = id;
        else if (c.restante == m.restante && mejor != actual && antes(c, m)) mejor = id;
    }
    return mejor;
}

int RoundRobin::elegir(const std::vector<Proceso>&, const std::vector<int>& listos,
                       int actual, int tiempoEnCpu) const {
    if (actual == -1) return listos.empty() ? -1 : listos.front();
    if (tiempoEnCpu >= quantum_ && !listos.empty()) return listos.front();  // quantum agotado
    return actual;
}

std::unique_ptr<Planificador> crearPlanificador(TipoPolitica tipo, int quantum) {
    switch (tipo) {
        case TipoPolitica::FCFS: return std::make_unique<FCFS>();
        case TipoPolitica::SPN:  return std::make_unique<SPN>();
        case TipoPolitica::SJF:  return std::make_unique<SJF>();
        case TipoPolitica::SRTF: return std::make_unique<SRTF>();
        case TipoPolitica::RR:   return std::make_unique<RoundRobin>(quantum);
    }
    return std::make_unique<FCFS>();
}
