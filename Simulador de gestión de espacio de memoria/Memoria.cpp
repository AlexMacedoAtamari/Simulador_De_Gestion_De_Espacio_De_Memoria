#include "Memoria.h"
#include <algorithm>

// ---------------- Políticas de ajuste ----------------
int PrimerAjuste::elegir(const std::vector<Bloque>& bloques, int tam) const {
    for (std::size_t i = 0; i < bloques.size(); ++i)
        if (bloques[i].libre() && bloques[i].tamano >= tam) return static_cast<int>(i);
    return -1;
}

int MejorAjuste::elegir(const std::vector<Bloque>& bloques, int tam) const {
    int mejor = -1;
    for (std::size_t i = 0; i < bloques.size(); ++i) {
        const Bloque& b = bloques[i];
        if (!b.libre() || b.tamano < tam) continue;
        if (mejor < 0 || b.tamano < bloques[mejor].tamano) mejor = static_cast<int>(i);   // estricto: empate -> el primero
    }
    return mejor;
}

int PeorAjuste::elegir(const std::vector<Bloque>& bloques, int tam) const {
    int peor = -1;
    for (std::size_t i = 0; i < bloques.size(); ++i) {
        const Bloque& b = bloques[i];
        if (!b.libre() || b.tamano < tam) continue;
        if (peor < 0 || b.tamano > bloques[peor].tamano) peor = static_cast<int>(i);      // estricto: empate -> el primero
    }
    return peor;
}

// ---------------- GestorMemoria ----------------
int GestorMemoria::total() const {
    int s = 0;
    for (const Bloque& b : bloques_) s += b.tamano;
    return s;
}

int GestorMemoria::huecoMayor() const {
    int m = 0;
    for (const Bloque& b : bloques_)
        if (b.libre()) m = std::max(m, b.tamano);
    return m;
}

int GestorMemoria::huecos() const {
    int n = 0;
    for (const Bloque& b : bloques_)
        if (b.libre()) ++n;
    return n;
}

const Bloque* GestorMemoria::ubicacion(int idProc) const {
    for (const Bloque& b : bloques_)
        if (b.proceso == idProc) return &b;
    return nullptr;
}

IndicadoresMemoria GestorMemoria::indicadores(int esperaId, int esperaTam) const {
    IndicadoresMemoria r;
    r.total = total();
    for (const Bloque& b : bloques_) {
        if (b.libre()) {
            r.libre += b.tamano;
            ++r.huecos;
            r.huecoMayor = std::max(r.huecoMayor, b.tamano);
        } else {
            r.procesosKB += b.usado;
            r.fragInterna += b.tamano - b.usado;
        }
    }
    r.ocupado = r.procesosKB + r.fragInterna;
    if (esperaId >= 0 && esperaTam > r.huecoMayor && r.libre >= esperaTam) {
        r.fragExterna = r.libre - r.huecoMayor;
        r.esperaId = esperaId;
        r.esperaTam = esperaTam;
    }
    return r;
}

// ---------------- Particiones fijas ----------------
ParticionesFijas::ParticionesFijas(const std::vector<int>& tamanos, std::unique_ptr<AjusteMemoria> ajuste)
    : GestorMemoria(std::move(ajuste)) {
    int dir = 0;
    for (int t : tamanos) {
        Bloque b;
        b.inicio = dir;
        b.tamano = t;
        bloques_.push_back(b);
        dir += t;
    }
}

bool ParticionesFijas::asignar(int idProc, int tam) {
    const int i = ajuste_->elegir(bloques_, tam);
    if (i < 0) return false;
    bloques_[i].proceso = idProc;
    bloques_[i].usado = tam;
    return true;
}

void ParticionesFijas::liberar(int idProc) {
    for (Bloque& b : bloques_)
        if (b.proceso == idProc) { b.proceso = -1; b.usado = 0; }
}

int ParticionesFijas::capacidadMaxima() const {
    int m = 0;
    for (const Bloque& b : bloques_) m = std::max(m, b.tamano);
    return m;
}

// ---------------- Particiones dinámicas ----------------
ParticionesDinamicas::ParticionesDinamicas(int total, std::unique_ptr<AjusteMemoria> ajuste)
    : GestorMemoria(std::move(ajuste)) {
    Bloque b;
    b.inicio = 0;
    b.tamano = total;
    bloques_.push_back(b);
}

bool ParticionesDinamicas::asignar(int idProc, int tam) {
    const int i = ajuste_->elegir(bloques_, tam);
    if (i < 0) return false;
    Bloque hueco = bloques_[i];
    bloques_[i].tamano = tam;                           // el proceso ocupa el comienzo del hueco
    bloques_[i].proceso = idProc;
    bloques_[i].usado = tam;
    if (hueco.tamano > tam) {                           // lo que sobra queda como un hueco nuevo
        Bloque resto;
        resto.inicio = hueco.inicio + tam;
        resto.tamano = hueco.tamano - tam;
        bloques_.insert(bloques_.begin() + i + 1, resto);
    }
    return true;
}

void ParticionesDinamicas::liberar(int idProc) {
    for (Bloque& b : bloques_)
        if (b.proceso == idProc) { b.proceso = -1; b.usado = 0; }
    // Unir huecos contiguos.
    for (std::size_t i = 0; i + 1 < bloques_.size();) {
        if (bloques_[i].libre() && bloques_[i + 1].libre()) {
            bloques_[i].tamano += bloques_[i + 1].tamano;
            bloques_.erase(bloques_.begin() + i + 1);
        } else {
            ++i;
        }
    }
}

// ---------------- Configuración y utilidades ----------------
int ConfigMemoria::memoriaTotal() const {
    if (tipo == TipoParticion::Dinamica) return total;
    int s = 0;
    for (int p : particiones) s += p;
    return s;
}

std::unique_ptr<AjusteMemoria> crearAjuste(TipoAjuste tipo) {
    switch (tipo) {
        case TipoAjuste::Primer: return std::make_unique<PrimerAjuste>();
        case TipoAjuste::Mejor:  return std::make_unique<MejorAjuste>();
        case TipoAjuste::Peor:   return std::make_unique<PeorAjuste>();
    }
    return std::make_unique<PrimerAjuste>();
}

std::unique_ptr<GestorMemoria> crearGestor(const ConfigMemoria& cfg) {
    if (cfg.tipo == TipoParticion::Fija)
        return std::make_unique<ParticionesFijas>(cfg.particiones, crearAjuste(cfg.ajuste));
    return std::make_unique<ParticionesDinamicas>(cfg.total, crearAjuste(cfg.ajuste));
}

Instantanea instantaneaVacia(const ConfigMemoria& cfg, int numProcesos) {
    std::unique_ptr<GestorMemoria> g = crearGestor(cfg);
    Instantanea s;
    s.bloques = g->bloques();
    s.ind = g->indicadores(-1, 0);
    s.estado.assign(numProcesos, MemNoLlego);
    return s;
}
