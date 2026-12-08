#include "Widgets.h"

// ---------------- Boton ----------------
void Boton::configurar(const sf::Font& fuente, const std::string& texto, float x, float y, float w, float h) {
    caja_.setPosition(x, y);
    caja_.setSize(sf::Vector2f(w, h));
    caja_.setOutlineThickness(1.f);
    texto_.setFont(fuente);
    texto_.setCharacterSize(14);
    setTexto(texto);
    actualizarColores();
}

void Boton::setTexto(const std::string& texto) {
    texto_.setString(u8(texto));
    sf::FloatRect b = texto_.getLocalBounds();
    texto_.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    texto_.setPosition(caja_.getPosition() + caja_.getSize() / 2.f);
}

void Boton::setSeleccionado(bool s) { sel_ = s; actualizarColores(); }
void Boton::setHabilitado(bool h) { hab_ = h; actualizarColores(); }

void Boton::actualizarColores() {
    if (!hab_ && sel_) {
        caja_.setFillColor(sf::Color(40, 70, 115));
        caja_.setOutlineColor(sf::Color(60, 90, 135));
        texto_.setFillColor(sf::Color(170, 180, 200));
    } else if (!hab_) {
        caja_.setFillColor(sf::Color(35, 37, 48));
        caja_.setOutlineColor(sf::Color(55, 58, 75));
        texto_.setFillColor(sf::Color(110, 112, 125));
    } else if (sel_) {
        caja_.setFillColor(sf::Color(52, 120, 198));
        caja_.setOutlineColor(sf::Color(120, 170, 240));
        texto_.setFillColor(sf::Color::White);
    } else {
        caja_.setFillColor(sf::Color(48, 52, 72));
        caja_.setOutlineColor(sf::Color(90, 95, 120));
        texto_.setFillColor(sf::Color(230, 230, 235));
    }
}

bool Boton::contiene(sf::Vector2f p) const { return hab_ && caja_.getGlobalBounds().contains(p); }

void Boton::dibujar(sf::RenderTarget& destino) const {
    destino.draw(caja_);
    destino.draw(texto_);
}

// ---------------- Contador ----------------
void Contador::configurar(const sf::Font& fuente, float x, float y, int valor, int minimo, int maximo) {
    x_ = x; y_ = y; min_ = minimo; max_ = maximo;
    menos_.configurar(fuente, "-", x, y, 24, 24);
    mas_.configurar(fuente, "+", x + 64, y, 24, 24);
    texto_.setFont(fuente);
    texto_.setCharacterSize(14);
    setValor(valor);
}

void Contador::setValor(int v) {
    valor_ = v < min_ ? min_ : (v > max_ ? max_ : v);
    actualizarTexto();
}

void Contador::actualizarTexto() {
    texto_.setString(std::to_string(valor_));
    sf::FloatRect b = texto_.getLocalBounds();
    texto_.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    texto_.setPosition(x_ + 44.f, y_ + 12.f);
}

bool Contador::clic(sf::Vector2f p) {
    const int antes = valor_;
    if (menos_.contiene(p) && valor_ > min_) setValor(valor_ - paso_);
    else if (mas_.contiene(p) && valor_ < max_) setValor(valor_ + paso_);
    return valor_ != antes;
}

void Contador::dibujar(sf::RenderTarget& destino, bool habilitado) {
    menos_.setHabilitado(habilitado);
    mas_.setHabilitado(habilitado);
    texto_.setFillColor(habilitado ? sf::Color(240, 240, 240) : sf::Color(130, 132, 145));
    menos_.dibujar(destino);
    mas_.dibujar(destino);
    destino.draw(texto_);
}

// ---------------- Selector ----------------
void Selector::configurar(const sf::Font& fuente, const std::vector<std::string>& opciones,
                          float x, float y, float w, float h, float separacion) {
    botones_.assign(opciones.size(), Boton());
    for (std::size_t i = 0; i < opciones.size(); ++i)
        botones_[i].configurar(fuente, opciones[i], x, y + i * (h + separacion), w, h);
    sel_ = 0;
}

void Selector::configurarHorizontal(const sf::Font& fuente, const std::vector<std::string>& opciones,
                                    float x, float y, float w, float h, float separacion) {
    botones_.assign(opciones.size(), Boton());
    for (std::size_t i = 0; i < opciones.size(); ++i)
        botones_[i].configurar(fuente, opciones[i], x + i * (w + separacion), y, w, h);
    sel_ = 0;
}

bool Selector::clic(sf::Vector2f p) {
    for (std::size_t i = 0; i < botones_.size(); ++i) {
        if (botones_[i].contiene(p)) {
            if (sel_ == static_cast<int>(i)) return false;
            sel_ = static_cast<int>(i);
            return true;
        }
    }
    return false;
}

void Selector::dibujar(sf::RenderTarget& destino, bool habilitado) {
    for (std::size_t i = 0; i < botones_.size(); ++i) {
        botones_[i].setHabilitado(habilitado);
        botones_[i].setSeleccionado(static_cast<int>(i) == sel_);
        botones_[i].dibujar(destino);
    }
}
