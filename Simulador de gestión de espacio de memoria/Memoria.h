#pragma once
#include <memory>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------------------
//  Gestión de memoria contigua: particiones fijas y dinámicas, con las políticas de
//  ajuste Primer, Mejor y Peor. No depende de SFML. Unidad: KB.
// ---------------------------------------------------------------------------------------

enum class TipoParticion { Fija, Dinamica };
enum class TipoAjuste { Primer, Mejor, Peor };

// Un bloque de memoria: una partición (fijas) o un trozo ocupado/libre (dinámicas).
struct Bloque {
    int inicio = 0;       // dirección inicial (KB)
    int tamano = 0;       // tamaño del bloque (KB)
    int proceso = -1;     // id del proceso que lo ocupa, -1 si está libre
    int usado = 0;        // KB que realmente necesita el proceso (<= tamano)

    bool libre() const { return proceso < 0; }
    int fragInterna() const { return libre() ? 0 : tamano - usado; }   // desperdicio dentro del bloque
};

// Medidas de un instante, en KB. Los porcentajes se calculan sobre la memoria total.
struct IndicadoresMemoria {
    int total = 0;
    int procesosKB = 0;     // memoria que los procesos realmente usan
    int fragInterna = 0;    // desperdicio dentro de bloques asignados (solo particiones fijas)
    int ocupado = 0;        // memoria asignada = procesosKB + fragInterna
    int libre = 0;          // suma de todos los huecos libres
    int huecos = 0;         // cantidad de huecos libres
    int huecoMayor = 0;     // hueco libre más grande
    int fragExterna = 0;    // ver GestorMemoria::indicadores()
    int esperaId = -1;      // proceso en espera que no cabe en ningún hueco (-1 si no hay)
    int esperaTam = 0;

    double pct(int kb) const { return total > 0 ? 100.0 * kb / total : 0.0; }
};

// ---------------- Políticas de ajuste (una clase por política) ----------------
// Reciben los bloques en orden de dirección y devuelven el índice del bloque libre elegido
// (o -1 si ningún bloque libre alcanza). Empates: gana el de menor dirección.
class AjusteMemoria {
public:
    virtual ~AjusteMemoria() = default;
    virtual std::string nombre() const = 0;
    virtual int elegir(const std::vector<Bloque>& bloques, int tam) const = 0;
};

class PrimerAjuste : public AjusteMemoria {      // el primer hueco que alcanza
public:
    std::string nombre() const override { return "Primer ajuste"; }
    int elegir(const std::vector<Bloque>& bloques, int tam) const override;
};

class MejorAjuste : public AjusteMemoria {       // el hueco más pequeño que alcanza
public:
    std::string nombre() const override { return "Mejor ajuste"; }
    int elegir(const std::vector<Bloque>& bloques, int tam) const override;
};

class PeorAjuste : public AjusteMemoria {        // el hueco más grande
public:
    std::string nombre() const override { return "Peor ajuste"; }
    int elegir(const std::vector<Bloque>& bloques, int tam) const override;
};

// ---------------- Gestores de memoria ----------------
class GestorMemoria {
public:
    explicit GestorMemoria(std::unique_ptr<AjusteMemoria> ajuste) : ajuste_(std::move(ajuste)) {}
    virtual ~GestorMemoria() = default;

    virtual std::string nombre() const = 0;
    virtual TipoParticion tipo() const = 0;
    virtual bool asignar(int idProc, int tam) = 0;    // false si ningún hueco alcanza ahora
    virtual void liberar(int idProc) = 0;
    virtual int capacidadMaxima() const = 0;          // mayor proceso que podría caber algún día

    int total() const;
    int huecoMayor() const;
    int huecos() const;
    const Bloque* ubicacion(int idProc) const;        // bloque de un proceso, o nullptr
    const std::vector<Bloque>& bloques() const { return bloques_; }
    const AjusteMemoria& ajuste() const { return *ajuste_; }

    // Indicadores del instante. esperaId/esperaTam: primer proceso de la cola de memoria
    // (-1/0 si no hay). Fragmentación externa (definición del trabajo): si ese proceso no cabe en
    // ningún hueco aunque el espacio libre total sí alcanzaría, es el espacio libre que queda
    // fuera del hueco mayor (libre - huecoMayor); en cualquier otro caso es 0.
    IndicadoresMemoria indicadores(int esperaId, int esperaTam) const;

protected:
    std::vector<Bloque> bloques_;
    std::unique_ptr<AjusteMemoria> ajuste_;
};

// Particiones fijas: tamaños definidos de antemano; un proceso ocupa una partición completa,
// y lo que sobra dentro de ella es fragmentación interna.
class ParticionesFijas : public GestorMemoria {
public:
    ParticionesFijas(const std::vector<int>& tamanos, std::unique_ptr<AjusteMemoria> ajuste);
    std::string nombre() const override { return "Particiones fijas"; }
    TipoParticion tipo() const override { return TipoParticion::Fija; }
    bool asignar(int idProc, int tam) override;
    void liberar(int idProc) override;
    int capacidadMaxima() const override;
};

// Particiones dinámicas: el hueco elegido se parte en "proceso + hueco restante"; al liberar se
// unen los huecos contiguos. No hay fragmentación interna.
class ParticionesDinamicas : public GestorMemoria {
public:
    ParticionesDinamicas(int total, std::unique_ptr<AjusteMemoria> ajuste);
    std::string nombre() const override { return "Particiones dinámicas"; }
    TipoParticion tipo() const override { return TipoParticion::Dinamica; }
    bool asignar(int idProc, int tam) override;
    void liberar(int idProc) override;
    int capacidadMaxima() const override { return total(); }
};

// ---------------- Configuración y estado del tiempo ----------------
struct ConfigMemoria {
    TipoParticion tipo = TipoParticion::Dinamica;
    TipoAjuste ajuste = TipoAjuste::Primer;
    int total = 1000;                                   // memoria total (solo dinámicas)
    std::vector<int> particiones{100, 150, 200, 250, 300};   // tamaños (solo fijas)

    int memoriaTotal() const;                           // fijas: suma de las particiones
};

std::unique_ptr<AjusteMemoria> crearAjuste(TipoAjuste tipo);
std::unique_ptr<GestorMemoria> crearGestor(const ConfigMemoria& cfg);

// Estado de un proceso respecto a la memoria en un instante.
enum EstadoMemoria { MemNoLlego = 0, MemEsperando, MemEnMemoria, MemTerminado, MemNoCabe };

// Fotografía de la memoria en un instante de tiempo (para dibujar el historial).
struct Instantanea {
    int tiempo = 0;
    std::vector<Bloque> bloques;
    IndicadoresMemoria ind;
    std::vector<int> esperando;      // ids en la cola de memoria, en orden FIFO
    std::vector<int> estado;         // EstadoMemoria de cada proceso
};

Instantanea instantaneaVacia(const ConfigMemoria& cfg, int numProcesos);
