#include "Simulador.h"
#include <algorithm>

void Simulador::reiniciar() {
    plan_.reset();
    procs_.clear();
    listos_.clear();
    gantt_.clear();
    t_ = 0;
    actual_ = -1;
    tiempoEnCpu_ = 0;
    terminados_ = 0;
    iniciado_ = false;
    terminado_ = false;
    gestor_.reset();
    esperaMem_.clear();
    snaps_.clear();
    aEjecutar_ = 0;
}

void Simulador::iniciar(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum) {
    memActiva_ = false;
    iniciarInterno(procesos, politica, quantum);
}

void Simulador::iniciarConMemoria(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum,
                                  const ConfigMemoria& cfg) {
    const ConfigMemoria copia = cfg;        // cfg podría ser un miembro de este objeto
    memActiva_ = true;
    cfgMem_ = copia;
    iniciarInterno(procesos, politica, quantum);
}

void Simulador::iniciarInterno(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum) {
    reiniciar();
    procsOrig_ = procesos;          // copia para retroceder()
    tipo_ = politica;
    quantum_ = quantum;
    procs_ = procesos;
    for (std::size_t i = 0; i < procs_.size(); ++i) {
        procs_[i].id = static_cast<int>(i);     // el id coincide con la posición
        procs_[i].reiniciar();
    }
    plan_ = crearPlanificador(politica, quantum);
    iniciado_ = true;
    if (memActiva_) {
        gestor_ = crearGestor(cfgMem_);
        for (Proceso& p : procs_)               // los que nunca caben no se ejecutan ni bloquean la cola
            p.rechazado = p.tamano > gestor_->capacidadMaxima() || p.tamano <= 0;
    }
    aEjecutar_ = 0;
    for (const Proceso& p : procs_) if (!p.rechazado) ++aEjecutar_;
    if (aEjecutar_ == 0) { terminado_ = true; return; }

    // La simulación comienza cuando entra el primer proceso.
    t_ = procs_[0].llegada;
    for (const Proceso& p : procs_) if (!p.rechazado) { t_ = p.llegada; break; }
    for (const Proceso& p : procs_) if (!p.rechazado) t_ = std::min(t_, p.llegada);
    t0_ = t_;
    gantt_.assign(t_, -1);
}

bool Simulador::retroceder() {
    if (!iniciado_ || pasosDados() <= 0) return false;
    const int objetivo = pasosDados() - 1;
    // Copias locales: iniciar() limpia los miembros antes de usarlos.
    const std::vector<Proceso> procs = procsOrig_;
    const TipoPolitica tipo = tipo_;
    const int q = quantum_;
    const bool mem = memActiva_;
    const ConfigMemoria cfg = cfgMem_;
    if (mem) iniciarConMemoria(procs, tipo, q, cfg);
    else iniciar(procs, tipo, q);
    for (int i = 0; i < objetivo; ++i) paso();
    return true;
}

bool Simulador::paso() {
    if (!iniciado_ || terminado_) return false;

    // 1) Llegadas de este instante (en orden de creación).
    //    Con memoria, el proceso entra primero a la cola de espera de memoria y luego se admite
    //    (FIFO, el primero bloquea a los siguientes) si cabe en algún hueco.
    for (const Proceso& p : procs_) {
        if (p.llegada != t_ || p.rechazado) continue;
        if (memActiva_) esperaMem_.push_back(p.id);
        else listos_.push_back(p.id);
    }
    if (memActiva_) {
        while (!esperaMem_.empty() && gestor_->asignar(esperaMem_.front(), procs_[esperaMem_.front()].tamano)) {
            listos_.push_back(esperaMem_.front());
            esperaMem_.erase(esperaMem_.begin());
        }
        tomarInstantanea();
    }

    // 2) La política decide quién usa la CPU. El proceso expulsado entra a la cola
    //    DESPUÉS de las llegadas de este instante.
    int elegido = plan_->elegir(procs_, listos_, actual_, tiempoEnCpu_);
    if (elegido != actual_) {
        if (actual_ != -1) listos_.push_back(actual_);
        if (elegido != -1)
            listos_.erase(std::find(listos_.begin(), listos_.end(), elegido));
        actual_ = elegido;
        tiempoEnCpu_ = 0;
    } else if (actual_ != -1 && plan_->quantum() > 0 && tiempoEnCpu_ >= plan_->quantum()) {
        tiempoEnCpu_ = 0;   // Round Robin sin competencia: renueva el quantum
    }

    // 3) Ejecuta una unidad de tiempo (cambio de contexto = 0).
    if (actual_ == -1) {
        gantt_.push_back(-1);
    } else {
        Proceso& p = procs_[actual_];
        if (p.inicio < 0) p.inicio = t_;
        gantt_.push_back(actual_);
        --p.restante;
        ++tiempoEnCpu_;
        if (p.restante == 0) {
            p.fin = t_ + 1;
            p.retorno = p.fin - p.llegada;
            p.espera = p.retorno - p.rafaga;
            ++terminados_;
            if (memActiva_) gestor_->liberar(p.id);
            actual_ = -1;
            tiempoEnCpu_ = 0;
        }
    }
    ++t_;
    if (terminados_ == aEjecutar_) {
        terminado_ = true;
        if (memActiva_) tomarInstantanea();     // memoria final, ya liberada
    }
    return !terminado_;
}

void Simulador::tomarInstantanea() {
    Instantanea s;
    s.tiempo = t_;
    s.bloques = gestor_->bloques();
    const int eid = esperaMem_.empty() ? -1 : esperaMem_.front();
    s.ind = gestor_->indicadores(eid, eid >= 0 ? procs_[eid].tamano : 0);
    s.esperando = esperaMem_;
    s.estado.assign(procs_.size(), MemNoLlego);
    for (const Proceso& p : procs_) {
        int e = MemNoLlego;
        if (p.rechazado) e = MemNoCabe;
        else if (p.finalizado() && p.fin <= t_) e = MemTerminado;
        else if (p.llegada <= t_) e = MemEnMemoria;
        s.estado[p.id] = e;
    }
    for (int id : esperaMem_) s.estado[id] = MemEsperando;
    snaps_.push_back(s);
}

void Simulador::ejecutarCompleto() {
    while (paso()) {}
}

std::string Simulador::nombrePolitica() const {
    return plan_ ? plan_->nombre() : std::string();
}

double Simulador::promedioRetorno() const {
    if (!terminado_ || aEjecutar_ == 0) return 0.0;
    double s = 0;
    for (const Proceso& p : procs_) if (!p.rechazado) s += p.retorno;
    return s / aEjecutar_;
}

double Simulador::promedioEspera() const {
    if (!terminado_ || aEjecutar_ == 0) return 0.0;
    double s = 0;
    for (const Proceso& p : procs_) if (!p.rechazado) s += p.espera;
    return s / aEjecutar_;
}
