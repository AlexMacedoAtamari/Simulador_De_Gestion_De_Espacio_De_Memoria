#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Convierte texto UTF-8 (con tildes y ñ) a sf::String.
inline sf::String u8(const std::string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

// Botón rectangular con texto.
class Boton {
public:
    void configurar(const sf::Font& fuente, const std::string& texto, float x, float y, float w, float h);
    void setTexto(const std::string& texto);
    void setSeleccionado(bool s);
    void setHabilitado(bool h);
    bool contiene(sf::Vector2f p) const;
    void dibujar(sf::RenderTarget& destino) const;

private:
    void actualizarColores();
    sf::RectangleShape caja_;
    sf::Text texto_;
    bool sel_ = false;
    bool hab_ = true;
};

// Control numérico con botones  [-] valor [+].
class Contador {
public:
    void configurar(const sf::Font& fuente, float x, float y, int valor, int minimo, int maximo);
    int valor() const { return valor_; }
    void setValor(int v);
    void setPaso(int p) { paso_ = p < 1 ? 1 : p; }   // cuánto suma/resta cada clic (por defecto 1)
    bool clic(sf::Vector2f p);            // true si el valor cambió
    void dibujar(sf::RenderTarget& destino, bool habilitado);

private:
    void actualizarTexto();
    Boton menos_, mas_;
    sf::Text texto_;
    int valor_ = 0, min_ = 0, max_ = 0, paso_ = 1;
    float x_ = 0, y_ = 0;
};

// Lista vertical de opciones excluyentes (una seleccionada).
class Selector {
public:
    void configurar(const sf::Font& fuente, const std::vector<std::string>& opciones,
                    float x, float y, float w, float h, float separacion);
    // Opciones una al lado de otra (ancho w cada una).
    void configurarHorizontal(const sf::Font& fuente, const std::vector<std::string>& opciones,
                              float x, float y, float w, float h, float separacion);
    int seleccion() const { return sel_; }
    void setSeleccion(int s) { sel_ = s; }
    bool clic(sf::Vector2f p);            // true si cambió la selección
    void dibujar(sf::RenderTarget& destino, bool habilitado);

private:
    std::vector<Boton> botones_;
    int sel_ = 0;
};
