#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "Memoria.h"
#include "Simulador.h"
#include "Widgets.h"

// Pestaña "Memoria": simulador de gestión de espacio libre (particiones fijas/dinámicas,
// primer/mejor/peor ajuste) junto con la planificación de procesos.
// Tiene su propio Simulador y su propio reloj; Aplicacion solo le pasa clics y el tiempo.
class VistaMemoria {
public:
    void configurar(const sf::Font& fuente);
    void clic(sf::Vector2f pos);
    void actualizar(float dt);
    void dibujar(sf::RenderTarget& d, const sf::Font& f);
    void pausar();                  // se llama al cambiar de pestaña

private:
    enum class Estado { Configuracion, Ejecutando, Pausado, Terminado };
    static constexpr int MAX_PROC = 6;
    struct Fila { Contador llegada, rafaga, tamano; };

    bool editable() const { return estado_ == Estado::Configuracion || estado_ == Estado::Terminado; }
    bool puedeAdelantar() const { return estado_ == Estado::Ejecutando || estado_ == Estado::Pausado; }
    bool puedeRetroceder() const { return estado_ != Estado::Configuracion && sim_.pasosDados() > 0; }
    void construir();               // procesos y configuración desde los controles
    void recalcularPrevista();
    void datosCambiaron();
    void iniciar();
    void avanzar();
    void reiniciar();
    Instantanea actual() const;     // instantánea que se muestra ahora

    void dibujarControles(sf::RenderTarget& d, const sf::Font& f);
    void dibujarMapa(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const;
    void dibujarHistorial(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const;
    void dibujarIndicadores(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const;

    Selector selPolitica_, selAjuste_, selTipo_, selPart_;
    Contador cQuantum_, cNum_, cTotal_, cVel_;
    Fila filas_[MAX_PROC];
    Boton bIniciar_, bPausa_, bReiniciar_, bAtras_, bAdelante_;

    Simulador sim_;
    Estado estado_ = Estado::Configuracion;
    std::vector<Proceso> procs_;
    ConfigMemoria cfg_;
    int columnas_ = 1;
    float acum_ = 0.f;
};
