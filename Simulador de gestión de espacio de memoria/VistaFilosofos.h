#pragma once
#include <SFML/Graphics.hpp>
#include "Filosofos.h"
#include "Widgets.h"

// Pantalla completa del problema de los filósofos comensales: controles (panel izquierdo),
// mesa con 5 filósofos y 5 tenedores, estadísticas y registro de eventos (zona derecha).
// Contiene la lógica con hilos (Filosofos); Aplicacion solo la dibuja y le pasa los clics.
class VistaFilosofos {
public:
    void configurar(const sf::Font& fuente);
    void clic(sf::Vector2f pos);
    void dibujar(sf::RenderTarget& d, const sf::Font& f);

    static sf::Color colorEstado(int estado, int filosofo);

private:
    void dibujarPanelControl(sf::RenderTarget& d, const sf::Font& f);
    void dibujarMesa(sf::RenderTarget& d, const sf::Font& f, sf::Vector2f centro) const;
    void dibujarEstadisticas(sf::RenderTarget& d, const sf::Font& f, float x, float y) const;
    void dibujarRegistro(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area) const;
    std::string textoEstadoGeneral() const;

    Filosofos fil_;                 // lógica con los 5 hilos
    Selector selModo_;              // solución / ingenua
    Contador cComidas_, cVel_;
    Boton bIniciar_, bDetener_;
};
