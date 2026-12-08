#pragma once
#include <atomic>
#include <chrono>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Problema de los Filósofos Comensales con hilos reales (std::thread) y un mutex por tenedor.
// No depende de SFML: los hilos solo escriben el estado y la ventana lo lee para dibujarlo.
//
//  - Modo::Solucion: cada filósofo toma sus dos tenedores a la vez con std::scoped_lock.
//                    Nunca espera con un solo tenedor en la mano, así que no hay interbloqueo.
//  - Modo::Ingenuo : toma primero el izquierdo, espera un momento y luego pide el derecho.
//                    Si los cinco toman el izquierdo a la vez, se produce un interbloqueo,
//                    que el programa detecta y muestra.
class Filosofos {
public:
    static constexpr int N = 5;                         // filósofos (y tenedores)
    enum class Modo { Solucion, Ingenuo };
    enum Estado { Pensando = 0, Hambriento, ConIzquierdo, Comiendo, Satisfecho, Bloqueado };

    Filosofos();
    ~Filosofos();
    Filosofos(const Filosofos&) = delete;
    Filosofos& operator=(const Filosofos&) = delete;

    void iniciar(Modo modo, int comidas);   // reinicia datos y lanza los 5 hilos
    void detener();                         // pide terminar y espera a los hilos (join)
    void setVelocidad(int v) { velocidad_ = v < 1 ? 1 : v; }   // 1 a 5: divide los tiempos

    // Consulta (segura desde el hilo de la ventana)
    bool iniciado() const { return iniciado_; }
    bool ejecutando() const { return activos_ > 0; }
    bool interbloqueo() const { return interbloqueo_; }
    bool detenidoPorUsuario() const { return detenidoUsuario_; }
    Modo modo() const { return modo_; }
    int comidasObjetivo() const { return comidas_; }
    int estado(int filosofo) const { return estado_[filosofo]; }
    int dueno(int tenedor) const { return dueno_[tenedor]; }          // -1 si está libre
    int comio(int filosofo) const { return comio_[filosofo]; }
    long long esperaMaxMs(int filosofo) const { return esperaMax_[filosofo]; }
    long long esperaTotalMs(int filosofo) const { return esperaTotal_[filosofo]; }
    std::vector<std::string> ultimosEventos(std::size_t n) const;

    static const char* nombreEstado(int estado);

private:
    void filosofo(int id);                  // cuerpo de cada hilo
    void comerSolucion(int id, int izq, int der, std::chrono::steady_clock::time_point t0);
    bool comerIngenuo(int id, int izq, int der, std::chrono::steady_clock::time_point t0);
    bool tomarDerecho(int id, int der);     // false si se pidió detener
    void registrarEspera(int id, std::chrono::steady_clock::time_point t0);
    void dormir(int ms) const;              // en tramos de 5 ms, para poder detener rápido
    void registrar(int id, const std::string& msg);
    void reiniciarDatos();

    std::mutex tenedor_[N];                 // un mutex por tenedor
    std::mutex control_;                    // protege el conteo de filósofos que esperan
    mutable std::mutex eventosMtx_;         // protege el registro de eventos
    std::deque<std::string> eventos_;
    std::vector<std::thread> hilos_;

    std::atomic<int> estado_[N];
    std::atomic<int> dueno_[N];
    std::atomic<int> comio_[N];
    std::atomic<long long> esperaMax_[N];
    std::atomic<long long> esperaTotal_[N];

    std::atomic<int> activos_{0};           // hilos que aún no terminaron
    std::atomic<int> esperando_{0};         // filósofos con el izquierdo que esperan el derecho
    std::atomic<int> velocidad_{1};
    std::atomic<bool> detener_{false};
    std::atomic<bool> interbloqueo_{false};
    std::atomic<bool> detenidoUsuario_{false};
    std::atomic<bool> iniciado_{false};

    Modo modo_ = Modo::Solucion;
    int comidas_ = 3;
    std::chrono::steady_clock::time_point inicio_;
};
