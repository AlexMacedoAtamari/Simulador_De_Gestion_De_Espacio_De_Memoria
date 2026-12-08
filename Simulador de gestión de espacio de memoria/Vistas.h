#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "InfoSistema.h"
#include "Proceso.h"
#include "Simulador.h"

namespace Vistas {
sf::Color colorProceso(int id);   // color distinto por proceso
void texto(sf::RenderTarget& d, const sf::Font& f, const std::string& s, float x, float y,
           unsigned tam = 14, sf::Color c = sf::Color(230, 230, 235), bool negrita = false);
void panel(sf::RenderTarget& d, float x, float y, float w, float h);
void barra(sf::RenderTarget& d, float x, float y, float w, float h, double fraccion, sf::Color c);
std::string num(double v);                              // "4.50"
std::string recortar(const std::string& s, std::size_t max);
}

// Resultado guardado de una política ya ejecutada (para comparar).
struct ResultadoPolitica {
    std::string nombre;
    double retorno = 0;
    double espera = 0;
};

// Diagrama de Gantt: una fila por proceso (A, B, C...) contra el tiempo (0, 1, 2...).
class DiagramaGantt {
public:
    void dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                 const std::vector<Proceso>& procs, const Simulador& sim, int columnas) const;
};

// Tabla: Proceso, Finaliza, T. llegada, T. ejecución, T. retorno, T. espera + promedios.
class TablaResultados {
public:
    void dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                 const std::vector<Proceso>& procs, const Simulador& sim) const;
};

class PanelComparacion {
public:
    void dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                 const std::vector<ResultadoPolitica>& resultados) const;
};

class PanelDispositivo {
public:
    void dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area, const InfoDispositivo& info) const;
};
