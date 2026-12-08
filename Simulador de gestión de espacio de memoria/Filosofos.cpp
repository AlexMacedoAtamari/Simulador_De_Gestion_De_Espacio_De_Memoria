#include "Filosofos.h"
#include <cstdio>

using std::chrono::duration_cast;
using std::chrono::milliseconds;
using std::chrono::steady_clock;

namespace {
// Tiempos base en milisegundos (se dividen entre la velocidad elegida).
const int PENSAR_BASE = 400;       // modo solución: 400 + 120 * id (cada uno piensa distinto)
const int PENSAR_PASO = 120;
const int PENSAR_INGENUO = 500;    // modo ingenuo: todos igual, para que pidan comida a la vez
const int PAUSA_INGENUO = 400;     // espera entre tomar el izquierdo y pedir el derecho
const int COMER = 1000;
}

Filosofos::Filosofos() { reiniciarDatos(); }

Filosofos::~Filosofos() { detener(); }

const char* Filosofos::nombreEstado(int e) {
    static const char* nombres[] = {"Pensando", "Hambriento", "Con tenedor izq.", "Comiendo",
                                    "Satisfecho", "Bloqueado"};
    return (e >= 0 && e <= Bloqueado) ? nombres[e] : "?";
}

void Filosofos::reiniciarDatos() {
    for (int i = 0; i < N; ++i) {
        estado_[i] = Pensando;
        dueno_[i] = -1;
        comio_[i] = 0;
        esperaMax_[i] = 0;
        esperaTotal_[i] = 0;
    }
    esperando_ = 0;
    interbloqueo_ = false;
    detenidoUsuario_ = false;
    std::lock_guard<std::mutex> g(eventosMtx_);
    eventos_.clear();
}

void Filosofos::iniciar(Modo modo, int comidas) {
    detener();                                  // termina una ejecución anterior, si la hay
    reiniciarDatos();
    modo_ = modo;
    comidas_ = comidas < 1 ? 1 : comidas;
    detener_ = false;
    inicio_ = steady_clock::now();
    activos_ = N;
    iniciado_ = true;
    registrar(-1, modo == Modo::Solucion ? "Inicio: solución (scoped_lock)"
                                         : "Inicio: modo ingenuo");
    for (int i = 0; i < N; ++i) hilos_.emplace_back(&Filosofos::filosofo, this, i);
}

void Filosofos::detener() {
    if (activos_ > 0) detenidoUsuario_ = true;  // se corta antes de terminar
    detener_ = true;
    for (std::thread& h : hilos_)
        if (h.joinable()) h.join();
    hilos_.clear();
}

void Filosofos::dormir(int ms) const {
    const int real = ms / velocidad_;
    const auto fin = steady_clock::now() + milliseconds(real);
    while (!detener_ && steady_clock::now() < fin)
        std::this_thread::sleep_for(milliseconds(5));
}

void Filosofos::registrar(int id, const std::string& msg) {
    const double t = duration_cast<milliseconds>(steady_clock::now() - inicio_).count() / 1000.0;
    char buf[160];
    if (id >= 0) std::snprintf(buf, sizeof(buf), "[%5.1f s] Filósofo %d %s", t, id, msg.c_str());
    else         std::snprintf(buf, sizeof(buf), "[%5.1f s] %s", t, msg.c_str());
    std::lock_guard<std::mutex> g(eventosMtx_);
    eventos_.push_back(buf);
    if (eventos_.size() > 200) eventos_.pop_front();
}

std::vector<std::string> Filosofos::ultimosEventos(std::size_t n) const {
    std::lock_guard<std::mutex> g(eventosMtx_);
    const std::size_t desde = eventos_.size() > n ? eventos_.size() - n : 0;
    return std::vector<std::string>(eventos_.begin() + desde, eventos_.end());
}

void Filosofos::registrarEspera(int id, steady_clock::time_point t0) {
    const long long ms = duration_cast<milliseconds>(steady_clock::now() - t0).count();
    esperaTotal_[id] += ms;
    if (ms > esperaMax_[id]) esperaMax_[id] = ms;       // solo este hilo escribe su posición
}

// ---------------- Cuerpo de cada filósofo ----------------
void Filosofos::filosofo(int id) {
    const int izq = id, der = (id + 1) % N;

    for (int i = 0; i < comidas_ && !detener_; ++i) {
        estado_[id] = Pensando;
        registrar(id, "piensa");
        dormir(modo_ == Modo::Solucion ? PENSAR_BASE + PENSAR_PASO * id : PENSAR_INGENUO);
        if (detener_) break;

        estado_[id] = Hambriento;
        registrar(id, "tiene hambre");
        const auto t0 = steady_clock::now();

        if (modo_ == Modo::Solucion) comerSolucion(id, izq, der, t0);
        else if (!comerIngenuo(id, izq, der, t0)) break;
    }

    if (!detener_) {
        estado_[id] = Satisfecho;
        registrar(id, "terminó de comer");
    }
    --activos_;
}

// Solución: ambos tenedores a la vez (std::scoped_lock evita el interbloqueo).
void Filosofos::comerSolucion(int id, int izq, int der, steady_clock::time_point t0) {
    std::scoped_lock t(tenedor_[izq], tenedor_[der]);
    dueno_[izq] = id;
    dueno_[der] = id;
    registrarEspera(id, t0);
    estado_[id] = Comiendo;
    registrar(id, "come");
    dormir(COMER);
    if (!detener_) ++comio_[id];
    registrar(id, "deja los tenedores");
    estado_[id] = Pensando;                             // antes de soltar: así el vecino que
    dueno_[izq] = -1;                                   // entre a comer nunca coincide en pantalla
    dueno_[der] = -1;
}

// Ingenuo: izquierdo, pausa y luego derecho. Devuelve false si se detuvo antes de comer.
bool Filosofos::comerIngenuo(int id, int izq, int der, steady_clock::time_point t0) {
    tenedor_[izq].lock();
    dueno_[izq] = id;
    estado_[id] = ConIzquierdo;
    registrar(id, "toma el tenedor izquierdo");
    dormir(PAUSA_INGENUO);                              // da tiempo a que los vecinos tomen el suyo

    if (!tomarDerecho(id, der)) {                       // se pidió detener: soltar y salir
        dueno_[izq] = -1;
        tenedor_[izq].unlock();
        return false;
    }
    dueno_[der] = id;
    registrarEspera(id, t0);
    estado_[id] = Comiendo;
    registrar(id, "come");
    dormir(COMER);
    if (!detener_) ++comio_[id];
    registrar(id, "deja los tenedores");
    estado_[id] = Pensando;
    dueno_[izq] = -1;
    dueno_[der] = -1;
    tenedor_[izq].unlock();
    tenedor_[der].unlock();
    return true;
}

// Espera el tenedor derecho sin bloquearse para siempre. Si los N filósofos están en esta
// espera, cada uno tiene su tenedor izquierdo y pide el que tiene su vecino: espera circular.
bool Filosofos::tomarDerecho(int id, int der) {
    {
        std::lock_guard<std::mutex> g(control_);
        ++esperando_;
    }
    bool ok = false;
    while (!detener_) {
        {
            // Intentar el tenedor y revisar el conteo es una sola operación bajo control_,
            // así nunca se cuenta como "esperando" a quien ya lo consiguió.
            std::lock_guard<std::mutex> g(control_);
            if (tenedor_[der].try_lock()) {
                --esperando_;
                ok = true;
                break;
            }
            if (esperando_ == N && !interbloqueo_) {
                interbloqueo_ = true;
                registrar(-1, "INTERBLOQUEO detectado");
            }
        }
        if (interbloqueo_) estado_[id] = Bloqueado;
        std::this_thread::sleep_for(milliseconds(5));
    }
    if (!ok) {
        std::lock_guard<std::mutex> g(control_);
        --esperando_;
    }
    return ok;
}
