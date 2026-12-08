#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "InfoSistema.h"
#include "Planificador.h"
#include "Proceso.h"
#include "Simulador.h"
#include "Vistas.h"
#include "VistaFilosofos.h"
#include "VistaMemoria.h"
#include "Widgets.h"

// Ventana principal: configuración, simulación en tiempo real, tabla, comparación y dispositivo.
class Aplicacion {
public:
    Aplicacion();
    void ejecutar();

private:
    enum class Estado { Configuracion, Ejecutando, Pausado, Terminado };
    enum class Pantalla { Planificacion, Filosofos, Memoria };   // pestañas
    struct FilaProceso {
        Contador llegada;
        Contador rafaga;
    };

    // Lógica
    void actualizar();
    void manejarClic(sf::Vector2f pos);
    bool editable() const { return estado_ == Estado::Configuracion || estado_ == Estado::Terminado; }
    TipoPolitica politicaActual() const { return static_cast<TipoPolitica>(selPolitica_.seleccion()); }
    void construirProcesosConfig();
    void recalcularPrevista();      // duración total (columnas del Gantt) con la configuración actual
    void ajustarNumProcesos();
    void datosCambiaron();          // cambió algún proceso: borra comparaciones y simulación
    void iniciar();
    void avanzar();
    void pausarSimulacion();        // deja el estado en Pausado
    void adelantarPaso();           // botón "Adelante": +1 unidad de tiempo
    void retrocederPaso();          // botón "Atrás": -1 unidad de tiempo
    bool puedeAdelantar() const { return estado_ == Estado::Ejecutando || estado_ == Estado::Pausado; }
    bool puedeRetroceder() const {
        return (estado_ == Estado::Ejecutando || estado_ == Estado::Pausado || estado_ == Estado::Terminado) &&
               sim_.pasosDados() > 0;
    }
    void reiniciarSimulacion();
    void guardarComparacion();

    // Dibujo
    void dibujar();
    void dibujarConfiguracion();

    static constexpr int MAX_PROC = 8;

    sf::RenderWindow ventana_;
    sf::Font fuente_;

    Selector selPolitica_;
    Contador cQuantum_, cNumProc_, cVel_;
    FilaProceso filas_[MAX_PROC];
    Boton bIniciar_, bPausa_, bReiniciar_;
    Boton bAtras_, bAdelante_;      // paso a paso durante la simulación
    Boton bTabPlan_, bTabFil_, bTabMem_;      // pestañas: Planificación | Filósofos comensales
    Pantalla pantalla_ = Pantalla::Planificacion;
    VistaFilosofos vistaFil_;
    VistaMemoria vistaMem_;

    Simulador sim_;
    Estado estado_ = Estado::Configuracion;
    std::vector<Proceso> procsConfig_;
    std::vector<ResultadoPolitica> comparacion_;
    int numProc_ = 4;
    int columnasPrevistas_ = 1;
    int columnasSim_ = 1;           // columnas de la simulación en curso/terminada

    InfoSistema info_;
    DiagramaGantt gantt_;
    TablaResultados tabla_;
    PanelComparacion panelComp_;
    PanelDispositivo panelDisp_;

    sf::Clock reloj_;
    float acumulado_ = 0.f;
    float acumInfo_ = 0.f;
};
