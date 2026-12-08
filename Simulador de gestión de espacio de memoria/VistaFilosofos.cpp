#include "VistaFilosofos.h"
#include <cmath>
#include <string>
#include "Vistas.h"

namespace {
const float PI = 3.14159265f;
const float RADIO_MESA = 100.f;       // plato central
const float RADIO_TENEDOR = 128.f;    // distancia de los tenedores al centro
const float RADIO_FILOSOFO = 195.f;   // distancia de los filósofos al centro
const float R_CIRCULO = 34.f;         // tamaño de cada filósofo
const sf::Color BLANCO(235, 235, 240);
const sf::Color TENUE(170, 175, 195);

// Ángulo (radianes) del filósofo i; el 0 queda arriba y avanza en sentido horario.
float anguloFilosofo(int i) { return (-90.f + 72.f * i) * PI / 180.f; }
// El tenedor k está entre el filósofo k-1 y el filósofo k (el filósofo k usa los tenedores k y k+1).
float anguloTenedor(int k) { return (-90.f + 72.f * k - 36.f) * PI / 180.f; }

sf::Vector2f punto(sf::Vector2f c, float radio, float ang) {
    return sf::Vector2f(c.x + radio * std::cos(ang), c.y + radio * std::sin(ang));
}

void textoCentrado(sf::RenderTarget& d, const sf::Font& f, const std::string& s, sf::Vector2f c,
                   unsigned tam, sf::Color col, bool negrita = false) {
    sf::Text t;
    t.setFont(f);
    t.setString(u8(s));
    t.setCharacterSize(tam);
    t.setFillColor(col);
    if (negrita) t.setStyle(sf::Text::Bold);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    t.setPosition(c);
    d.draw(t);
}
}

sf::Color VistaFilosofos::colorEstado(int estado, int filosofo) {
    switch (estado) {
        case Filosofos::Pensando:     return sf::Color(70, 78, 105);
        case Filosofos::Hambriento:   return sf::Color(241, 196, 15);
        case Filosofos::ConIzquierdo: return sf::Color(230, 126, 34);
        case Filosofos::Comiendo:     return Vistas::colorProceso(filosofo);
        case Filosofos::Satisfecho:   return sf::Color(46, 160, 100);
        case Filosofos::Bloqueado:    return sf::Color(200, 50, 50);
    }
    return sf::Color(70, 78, 105);
}

// ---------------- Controles ----------------
void VistaFilosofos::configurar(const sf::Font& fuente) {
    selModo_.configurar(fuente, {"Solución (scoped_lock)", "Ingenua (provoca interbloqueo)"}, 20, 40, 310, 28, 4);
    cComidas_.configurar(fuente, 240, 126, 3, 1, 5);     // comidas por filósofo
    cVel_.configurar(fuente, 240, 158, 1, 1, 5);         // x1 a x5
    bIniciar_.configurar(fuente, "Iniciar", 20, 200, 150, 32);
    bDetener_.configurar(fuente, "Detener", 180, 200, 150, 32);
}

void VistaFilosofos::clic(sf::Vector2f pos) {
    cVel_.clic(pos);                                    // la velocidad se puede cambiar siempre
    const bool corre = fil_.ejecutando();
    if (!corre) {
        selModo_.clic(pos);
        cComidas_.clic(pos);
        if (bIniciar_.contiene(pos))
            fil_.iniciar(selModo_.seleccion() == 0 ? Filosofos::Modo::Solucion : Filosofos::Modo::Ingenuo,
                         cComidas_.valor());
    } else if (bDetener_.contiene(pos)) {
        fil_.detener();                                 // en modo ingenuo libera a los bloqueados
    }
}

std::string VistaFilosofos::textoEstadoGeneral() const {
    if (!fil_.iniciado()) return "Listo para iniciar";
    if (fil_.interbloqueo()) return fil_.ejecutando() ? "INTERBLOQUEO (pulse Detener)" : "Interbloqueo (detenido)";
    if (fil_.ejecutando()) return "Ejecutando";
    return fil_.detenidoPorUsuario() ? "Detenido" : "Terminado sin interbloqueo";
}

void VistaFilosofos::dibujarPanelControl(sf::RenderTarget& d, const sf::Font& f) {
    using namespace Vistas;
    const bool corre = fil_.ejecutando();
    panel(d, 10, 10, 330, 700);
    texto(d, f, "Filósofos comensales", 20, 14, 16, sf::Color::White, true);
    selModo_.dibujar(d, !corre);

    texto(d, f, "Comidas por filósofo:", 20, 130, 14, BLANCO);
    cComidas_.dibujar(d, !corre);
    texto(d, f, "Velocidad (x1 a x5):", 20, 162, 14, BLANCO);
    cVel_.dibujar(d, true);

    bIniciar_.setHabilitado(!corre);
    bDetener_.setHabilitado(corre);
    bIniciar_.dibujar(d);
    bDetener_.dibujar(d);

    const bool alerta = fil_.interbloqueo();
    texto(d, f, "Estado:", 20, 250, 14, sf::Color::White, true);
    texto(d, f, textoEstadoGeneral(), 92, 250, 14, alerta ? sf::Color(235, 90, 90) : sf::Color(120, 210, 150), true);

    // Explicación del modo elegido.
    texto(d, f, "¿Cómo funciona?", 20, 290, 14, sf::Color::White, true);
    const char* solucion[] = {"Toma sus dos tenedores a la vez con",
                              "std::scoped_lock. Nunca espera con uno",
                              "solo en la mano, así que no se forma",
                              "la espera circular: no hay interbloqueo."};
    const char* ingenuo[] = {"Toma el tenedor izquierdo, espera un poco",
                             "y luego pide el derecho. Si los 5 toman el",
                             "izquierdo a la vez, cada uno espera el",
                             "tenedor de su vecino en círculo: queda",
                             "bloqueado. Se detecta y se muestra aquí;",
                             "pulse Detener para liberar los tenedores."};
    float y = 314.f;
    if (selModo_.seleccion() == 0) for (const char* l : solucion) { texto(d, f, l, 20, y, 13, TENUE); y += 18.f; }
    else                            for (const char* l : ingenuo)  { texto(d, f, l, 20, y, 13, TENUE); y += 18.f; }

    // Leyenda de colores.
    texto(d, f, "Estados", 20, 500, 14, sf::Color::White, true);
    for (int e = 0; e <= Filosofos::Bloqueado; ++e) {
        const float yy = 526.f + e * 22.f;
        sf::RectangleShape c(sf::Vector2f(14.f, 14.f));
        c.setPosition(22.f, yy + 3.f);
        c.setFillColor(e == Filosofos::Comiendo ? sf::Color(46, 204, 113) : colorEstado(e, 0));
        d.draw(c);
        texto(d, f, e == Filosofos::Comiendo ? "Comiendo (color del filósofo)" : Filosofos::nombreEstado(e),
              44, yy, 13, BLANCO);
    }
}

// ---------------- Dibujo principal ----------------
void VistaFilosofos::dibujar(sf::RenderTarget& d, const sf::Font& f) {
    fil_.setVelocidad(cVel_.valor());
    dibujarPanelControl(d, f);

    const sf::FloatRect area(350, 10, 1006, 700);
    Vistas::panel(d, area.left, area.top, area.width, area.height);
    Vistas::texto(d, f, "Mesa de los filósofos", area.left + 10, area.top + 6, 16,
                  sf::Color::White, true);
    dibujarMesa(d, f, sf::Vector2f(area.left + 330.f, area.top + 305.f));
    dibujarEstadisticas(d, f, area.left + 20.f, area.top + 548.f);
    dibujarRegistro(d, f, sf::FloatRect(area.left + 670.f, area.top + 40.f, area.width - 680.f, area.height - 50.f));
}

void VistaFilosofos::dibujarMesa(sf::RenderTarget& d, const sf::Font& f, sf::Vector2f c) const {
    const int N = Filosofos::N;

    sf::CircleShape mesa(RADIO_MESA);
    mesa.setOrigin(RADIO_MESA, RADIO_MESA);
    mesa.setPosition(c);
    mesa.setFillColor(sf::Color(44, 40, 38));
    mesa.setOutlineThickness(2.f);
    mesa.setOutlineColor(sf::Color(90, 80, 72));
    d.draw(mesa);

    // Tenedores (y la línea que los une con quien los tiene).
    for (int k = 0; k < N; ++k) {
        const float ang = anguloTenedor(k);
        const sf::Vector2f p = punto(c, RADIO_TENEDOR, ang);
        const int dueno = fil_.dueno(k);
        const bool ocupado = dueno >= 0;
        const sf::Color col = ocupado ? Vistas::colorProceso(dueno) : sf::Color(170, 175, 195);

        if (ocupado) {
            const sf::Vector2f q = punto(c, RADIO_FILOSOFO, anguloFilosofo(dueno));
            sf::Vertex linea[] = {sf::Vertex(p, col), sf::Vertex(q, col)};
            d.draw(linea, 2, sf::Lines);
        }
        sf::RectangleShape t(sf::Vector2f(38.f, 7.f));
        t.setOrigin(19.f, 3.5f);
        t.setPosition(p);
        t.setRotation(ang * 180.f / PI);
        t.setFillColor(col);
        d.draw(t);
        textoCentrado(d, f, "T" + std::to_string(k), punto(c, RADIO_TENEDOR - 22.f, ang), 11,
                      sf::Color(200, 205, 220));
    }

    // Filósofos.
    for (int i = 0; i < N; ++i) {
        const float ang = anguloFilosofo(i);
        const sf::Vector2f p = punto(c, RADIO_FILOSOFO, ang);
        const int e = fil_.estado(i);

        sf::CircleShape cir(R_CIRCULO);
        cir.setOrigin(R_CIRCULO, R_CIRCULO);
        cir.setPosition(p);
        cir.setFillColor(colorEstado(e, i));
        cir.setOutlineThickness(2.f);
        cir.setOutlineColor(sf::Color(230, 230, 240));
        d.draw(cir);

        textoCentrado(d, f, "F" + std::to_string(i), p, 18,
                      e == Filosofos::Hambriento ? sf::Color(25, 25, 30) : sf::Color::White, true);
        const float dy = (i == 0) ? -(R_CIRCULO + 14.f) : (R_CIRCULO + 14.f);   // arriba para F0, abajo para el resto
        textoCentrado(d, f, Filosofos::nombreEstado(e), sf::Vector2f(p.x, p.y + dy), 12, sf::Color(220, 222, 232));
    }

    // Mensaje central.
    if (fil_.interbloqueo()) {
        textoCentrado(d, f, "INTERBLOQUEO", sf::Vector2f(c.x, c.y - 14.f), 20, sf::Color(235, 70, 70), true);
        textoCentrado(d, f, "Todos tienen el tenedor izquierdo", sf::Vector2f(c.x, c.y + 10.f), 12,
                      sf::Color(230, 200, 200));
        textoCentrado(d, f, "y esperan el derecho", sf::Vector2f(c.x, c.y + 26.f), 12, sf::Color(230, 200, 200));
    } else if (fil_.iniciado() && !fil_.ejecutando() && !fil_.detenidoPorUsuario()) {
        textoCentrado(d, f, "Terminado", sf::Vector2f(c.x, c.y - 8.f), 20, sf::Color(80, 200, 130), true);
        textoCentrado(d, f, "sin interbloqueo", sf::Vector2f(c.x, c.y + 14.f), 12, sf::Color(190, 225, 205));
    } else if (!fil_.iniciado()) {
        textoCentrado(d, f, "Pulse Iniciar", c, 16, TENUE);
    }
}

void VistaFilosofos::dibujarEstadisticas(sf::RenderTarget& d, const sf::Font& f, float x, float y) const {
    using namespace Vistas;
    const float col[] = {0.f, 80.f, 220.f, 300.f, 450.f};
    const char* enc[] = {"Filósofo", "Estado", "Comió", "Espera prom. (ms)", "Espera máx. (ms)"};

    sf::RectangleShape cab(sf::Vector2f(630.f, 22.f));
    cab.setPosition(x, y);
    cab.setFillColor(sf::Color(48, 52, 72));
    d.draw(cab);
    for (int c = 0; c < 5; ++c) texto(d, f, enc[c], x + col[c] + 6.f, y + 2.f, 13, sf::Color::White, true);

    for (int i = 0; i < Filosofos::N; ++i) {
        const float yy = y + 26.f + i * 21.f;
        const int comio = fil_.comio(i);
        const long long prom = comio > 0 ? fil_.esperaTotalMs(i) / comio : 0;
        texto(d, f, "F" + std::to_string(i), x + col[0] + 6.f, yy, 13, colorProceso(i), true);
        texto(d, f, Filosofos::nombreEstado(fil_.estado(i)), x + col[1] + 6.f, yy, 13);
        texto(d, f, std::to_string(comio) + " / " + std::to_string(fil_.comidasObjetivo()), x + col[2] + 6.f, yy, 13);
        texto(d, f, comio > 0 ? std::to_string(prom) : "-", x + col[3] + 6.f, yy, 13);
        texto(d, f, comio > 0 ? std::to_string(fil_.esperaMaxMs(i)) : "-", x + col[4] + 6.f, yy, 13);
    }
}

void VistaFilosofos::dibujarRegistro(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect a) const {
    using namespace Vistas;
    panel(d, a.left, a.top, a.width, a.height);
    texto(d, f, "Registro de eventos", a.left + 10.f, a.top + 6.f, 14, sf::Color::White, true);
    const std::size_t maxLineas = static_cast<std::size_t>((a.height - 36.f) / 17.f);
    float y = a.top + 30.f;
    for (const std::string& linea : fil_.ultimosEventos(maxLineas)) {
        const bool alerta = linea.find("INTERBLOQUEO") != std::string::npos;
        texto(d, f, recortar(linea, 50), a.left + 10.f, y, 12,
              alerta ? sf::Color(235, 90, 90) : sf::Color(205, 208, 222), alerta);
        y += 17.f;
    }
}
