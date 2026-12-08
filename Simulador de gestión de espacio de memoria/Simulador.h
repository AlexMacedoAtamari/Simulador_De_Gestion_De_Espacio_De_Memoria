#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Memoria.h"
#include "Planificador.h"
#include "Proceso.h"

// Motor de simulación: avanza de a una unidad de tiempo con paso().
// No depende de SFML, por lo que puede probarse por separado.
class Simulador {
public:
    Simulador() = default;

    void iniciar(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum);
    // Igual que iniciar(), pero con gestión de memoria: un proceso entra a la cola de listos solo
    // cuando se le asigna memoria (cola de espera FIFO); la libera al terminar.
    void iniciarConMemoria(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum,
                           const ConfigMemoria& cfg);
    void reiniciar();               // Deja el simulador vacío
    bool paso();                    // Ejecuta 1 unidad; devuelve false si ya terminó
    void ejecutarCompleto();        // Corre hasta el final (para precalcular la duración)
    bool retroceder();              // Deshace 1 unidad (reproduce desde el inicio); false si no hay nada que deshacer
    int pasosDados() const { return t_ - t0_; }   // unidades ejecutadas desde que entró el primer proceso

    bool iniciado() const { return iniciado_; }
    bool terminado() const { return terminado_; }
    int tiempo() const { return t_; }
    int actual() const { return actual_; }
    const std::vector<int>& listos() const { return listos_; }
    const std::vector<int>& gantt() const { return gantt_; }   // id por unidad de tiempo (-1 = CPU libre)
    const std::vector<Proceso>& procesos() const { return procs_; }
    std::string nombrePolitica() const;

    // Memoria (solo con iniciarConMemoria)
    bool conMemoria() const { return memActiva_; }
    const ConfigMemoria& configMemoria() const { return cfgMem_; }
    const std::vector<Instantanea>& instantaneas() const { return snaps_; }   // una por unidad de tiempo desde t0 (+ final)
    const std::vector<int>& esperaMemoria() const { return esperaMem_; }
    const GestorMemoria* gestor() const { return gestor_.get(); }
    int inicioTiempo() const { return t0_; }

    double promedioRetorno() const;
    double promedioEspera() const;

private:
    std::unique_ptr<Planificador> plan_;
    // Datos de entrada guardados para poder reproducir la simulación al retroceder.
    std::vector<Proceso> procsOrig_;
    TipoPolitica tipo_ = TipoPolitica::FCFS;
    int quantum_ = 1;
    int t0_ = 0;                    // instante en que comienza (llegada del primer proceso)

    // Memoria
    bool memActiva_ = false;
    ConfigMemoria cfgMem_;
    std::unique_ptr<GestorMemoria> gestor_;
    std::vector<int> esperaMem_;            // cola FIFO de procesos que esperan memoria
    std::vector<Instantanea> snaps_;
    int aEjecutar_ = 0;                     // procesos que sí se ejecutan (sin rechazados)
    void tomarInstantanea();
    void iniciarInterno(const std::vector<Proceso>& procesos, TipoPolitica politica, int quantum);

    std::vector<Proceso> procs_;
    std::vector<int> listos_;
    std::vector<int> gantt_;
    int t_ = 0;
    int actual_ = -1;
    int tiempoEnCpu_ = 0;
    int terminados_ = 0;
    bool iniciado_ = false;
    bool terminado_ = false;
};
