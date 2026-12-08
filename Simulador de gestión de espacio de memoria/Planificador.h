#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Proceso.h"

enum class TipoPolitica { FCFS, SPN, SJF, SRTF, RR };

// Clase base abstracta: cada política decide qué proceso usa la CPU en este instante.
//  - listos: procesos en cola de listos (NO incluye al que está en CPU), en orden de cola.
//  - actual: id del proceso en CPU (-1 si la CPU está libre).
//  - tiempoEnCpu: unidades que lleva seguidas el proceso actual en CPU.
// Devuelve el id del proceso que debe ejecutar (-1 si ninguno).
class Planificador {
public:
    virtual ~Planificador() = default;
    virtual std::string nombre() const = 0;
    virtual bool expulsivo() const = 0;
    virtual int quantum() const { return 0; }   // > 0 solo en Round Robin
    virtual int elegir(const std::vector<Proceso>& procs, const std::vector<int>& listos,
                       int actual, int tiempoEnCpu) const = 0;
};

// First Come First Served (no expulsiva). Desempate: orden de creación.
class FCFS : public Planificador {
public:
    std::string nombre() const override { return "FCFS"; }
    bool expulsivo() const override { return false; }
    int elegir(const std::vector<Proceso>&, const std::vector<int>&, int, int) const override;
};

// Shortest Process Next (no expulsiva). Menor ráfaga; desempate: menor llegada, luego orden.
class SPN : public Planificador {
public:
    std::string nombre() const override { return "SPN"; }
    bool expulsivo() const override { return false; }
    int elegir(const std::vector<Proceso>&, const std::vector<int>&, int, int) const override;
};

// Shortest Remaining Time First (expulsiva). Menor tiempo restante.
// En empate NO expulsa al que ya está en CPU; luego menor llegada y orden.
class SRTF : public Planificador {
public:
    std::string nombre() const override { return "SRTF"; }
    bool expulsivo() const override { return true; }
    int elegir(const std::vector<Proceso>&, const std::vector<int>&, int, int) const override;
};

// SJF expulsivo: por acuerdo, se comporta igual que SRTF.
class SJF : public SRTF {
public:
    std::string nombre() const override { return "SJF"; }
};

// Round Robin (expulsiva) con quantum configurable.
class RoundRobin : public Planificador {
public:
    explicit RoundRobin(int q = 1) : quantum_(q < 1 ? 1 : q) {}
    std::string nombre() const override { return "RR (q=" + std::to_string(quantum_) + ")"; }
    bool expulsivo() const override { return true; }
    int quantum() const override { return quantum_; }
    int elegir(const std::vector<Proceso>&, const std::vector<int>&, int, int) const override;
private:
    int quantum_;
};

std::unique_ptr<Planificador> crearPlanificador(TipoPolitica tipo, int quantum);
