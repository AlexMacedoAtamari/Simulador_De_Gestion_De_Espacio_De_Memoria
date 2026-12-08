#pragma once
#include <string>

// Datos del dispositivo (Windows). Los valores "estáticos" se leen una vez
// y los de uso (CPU, RAM, procesos, ...) se refrescan con actualizar().
struct InfoDispositivo {
    std::string cpuNombre = "Desconocido";
    std::string gpuNombre = "Desconocida";
    int nucleos = 0;            // núcleos físicos
    int logicos = 0;            // procesadores lógicos (hilos de hardware)
    double cpuUso = 0.0;        // % de uso global de CPU
    double ramTotalGB = 0.0;
    double ramUsoGB = 0.0;
    int ramPct = 0;
    double vramTotalMB = 0.0;   // memoria de video dedicada
    double vramAppMB = 0.0;     // VRAM usada por esta aplicación
    double discoTotalGB = 0.0;  // unidad C:
    double discoLibreGB = 0.0;
    int procesos = 0;           // procesos del sistema
    int hilosSistema = 0;       // hilos activos en todo el sistema
    double memProcesoMB = 0.0;  // memoria de este simulador
    int hilosProceso = 0;       // hilos de este simulador
};

class InfoSistema {
public:
    InfoSistema();
    ~InfoSistema();
    InfoSistema(const InfoSistema&) = delete;
    InfoSistema& operator=(const InfoSistema&) = delete;

    void actualizar();
    const InfoDispositivo& info() const { return info_; }

private:
    void leerEstatico();
    void leerGpu();

    InfoDispositivo info_;
    unsigned long long idleAnt_ = 0, kernelAnt_ = 0, userAnt_ = 0;
    void* adaptador_ = nullptr;   // IDXGIAdapter1* elegido (se libera en el destructor)
};
