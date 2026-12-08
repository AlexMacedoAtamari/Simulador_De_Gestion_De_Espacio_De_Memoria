#include "Vistas.h"
#include <algorithm>
#include <cstdio>
#include "Widgets.h"

namespace Vistas {

sf::Color colorProceso(int id) {
    static const sf::Color paleta[] = {
        sf::Color(231, 76, 60),   // rojo
        sf::Color(52, 152, 219),  // azul
        sf::Color(46, 204, 113),  // verde
        sf::Color(241, 196, 15),  // amarillo
        sf::Color(155, 89, 182),  // morado
        sf::Color(230, 126, 34),  // naranja
        sf::Color(26, 188, 156),  // turquesa
        sf::Color(236, 112, 214)  // rosado
    };
    return paleta[(id < 0 ? 0 : id) % 8];
}

void texto(sf::RenderTarget& d, const sf::Font& f, const std::string& s, float x, float y,
           unsigned tam, sf::Color c, bool negrita) {
    sf::Text t;
    t.setFont(f);
    t.setString(u8(s));
    t.setCharacterSize(tam);
    t.setFillColor(c);
    if (negrita) t.setStyle(sf::Text::Bold);
    t.setPosition(x, y);
    d.draw(t);
}

void panel(sf::RenderTarget& d, float x, float y, float w, float h) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(sf::Color(30, 33, 48));
    r.setOutlineThickness(1.f);
    r.setOutlineColor(sf::Color(62, 67, 92));
    d.draw(r);
}

void barra(sf::RenderTarget& d, float x, float y, float w, float h, double fraccion, sf::Color c) {
    fraccion = std::max(0.0, std::min(1.0, fraccion));
    sf::RectangleShape fondo(sf::Vector2f(w, h));
    fondo.setPosition(x, y);
    fondo.setFillColor(sf::Color(48, 52, 72));
    d.draw(fondo);
    sf::RectangleShape relleno(sf::Vector2f(static_cast<float>(w * fraccion), h));
    relleno.setPosition(x, y);
    relleno.setFillColor(c);
    d.draw(relleno);
}

std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof(b), "%.2f", v);
    return b;
}

std::string recortar(const std::string& s, std::size_t max) {
    return s.size() <= max ? s : s.substr(0, max - 3) + "...";
}

}  // namespace Vistas

// ---------------- Diagrama de Gantt ----------------
void DiagramaGantt::dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                            const std::vector<Proceso>& procs, const Simulador& sim, int columnas) const {
    using namespace Vistas;
    panel(d, area.left, area.top, area.width, area.height);
    texto(d, f, "Diagrama de Gantt", area.left + 10, area.top + 6, 16,
          sf::Color::White, true);

    const float etiquetaW = 50.f, margen = 12.f, topEje = 52.f;
    const float x0 = area.left + etiquetaW + margen;
    const float anchoDisp = area.width - etiquetaW - 2 * margen;
    const int cols = std::max(columnas, 1);
    const float cw = std::min(44.f, anchoDisp / cols);
    const int n = static_cast<int>(procs.size());
    const float rh = n > 0 ? std::min(32.f, (area.height - topEje - 14.f) / n) : 30.f;
    const float y0 = area.top + topEje;
    const std::vector<int>& g = sim.gantt();

    // Eje de tiempo.
    const int salto = cw >= 22.f ? 1 : (cw >= 12.f ? 2 : 5);
    for (int c = 0; c < cols; c += salto) {
        std::string s = std::to_string(c);
        float dx = (cw - 7.f * s.size()) / 2.f;
        texto(d, f, s, x0 + c * cw + std::max(0.f, dx), y0 - 20.f, 12, sf::Color(170, 175, 195));
    }

    // Filas.
    for (int i = 0; i < n; ++i) {
        const Proceso& p = procs[i];
        const float y = y0 + i * rh;
        sf::Color col = colorProceso(p.id);
        texto(d, f, p.nombre, area.left + 22.f, y + rh / 2.f - 10.f, 16, col, true);

        for (int c = 0; c < cols; ++c) {
            sf::RectangleShape celda(sf::Vector2f(cw - 1.f, rh - 2.f));
            celda.setPosition(x0 + c * cw, y + 1.f);
            sf::Color fill(38, 41, 58);
            bool ejecuta = false;
            if (sim.iniciado() && c < static_cast<int>(g.size())) {
                if (g[c] == p.id) { fill = col; ejecuta = true; }
                else if (c >= p.llegada && (p.fin < 0 || c < p.fin)) fill = sf::Color(88, 92, 108);  // esperando
            }
            if (!sim.iniciado() && c == p.llegada) {          // marca la llegada antes de simular
                celda.setOutlineThickness(-2.f);
                celda.setOutlineColor(col);
            }
            celda.setFillColor(fill);
            d.draw(celda);
            if (ejecuta && cw >= 16.f)
                texto(d, f, p.nombre, x0 + c * cw + cw / 2.f - 5.f, y + rh / 2.f - 10.f, 14,
                      sf::Color(15, 15, 20), true);
        }
    }

    // Cursor del instante actual.
    if (sim.iniciado() && !sim.terminado() && sim.tiempo() <= cols) {
        sf::RectangleShape l(sf::Vector2f(2.f, rh * n + 6.f));
        l.setPosition(x0 + sim.tiempo() * cw - 1.f, y0 - 3.f);
        l.setFillColor(sf::Color(255, 255, 255, 190));
        d.draw(l);
    }
    if (n > 0)
        texto(d, f, "Gris = esperando en cola de listos | Color = ejecutando en CPU", area.left + 10,
              area.top + area.height - 20.f, 12, sf::Color(150, 155, 175));
}

// ---------------- Tabla de resultados ----------------
void TablaResultados::dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                              const std::vector<Proceso>& procs, const Simulador& sim) const {
    using namespace Vistas;
    panel(d, area.left, area.top, area.width, area.height);
    std::string titulo = "Tabla de resultados";
    if (sim.iniciado()) titulo += "  -  " + sim.nombrePolitica();
    texto(d, f, titulo, area.left + 10, area.top + 6, 16, sf::Color::White, true);

    const char* enc[] = {"Proceso", "Finaliza", "T. llegada", "T. ejecución", "T. retorno", "T. espera"};
    const float cw = (area.width - 20.f) / 6.f;
    const float x0 = area.left + 10.f;
    const float yEnc = area.top + 34.f;

    sf::RectangleShape cab(sf::Vector2f(area.width - 20.f, 22.f));
    cab.setPosition(x0, yEnc);
    cab.setFillColor(sf::Color(48, 52, 72));
    d.draw(cab);
    for (int c = 0; c < 6; ++c)
        texto(d, f, enc[c], x0 + c * cw + 8.f, yEnc + 2.f, 14, sf::Color::White, true);

    const int n = static_cast<int>(procs.size());
    const float rh = n > 0 ? std::min(22.f, (area.height - 34.f - 22.f - 30.f) / n) : 22.f;
    float y = yEnc + 24.f;
    for (int i = 0; i < n; ++i, y += rh) {
        const Proceso& p = procs[i];
        std::string v[6] = {p.nombre,
                            p.finalizado() ? std::to_string(p.fin) : "-",
                            std::to_string(p.llegada),
                            std::to_string(p.rafaga),
                            p.finalizado() ? std::to_string(p.retorno) : "-",
                            p.finalizado() ? std::to_string(p.espera) : "-"};
        for (int c = 0; c < 6; ++c)
            texto(d, f, v[c], x0 + c * cw + 8.f, y, 14,
                  c == 0 ? colorProceso(p.id) : sf::Color(225, 225, 230), c == 0);
    }

    // Promedios debajo de T. retorno y T. espera.
    sf::RectangleShape sep(sf::Vector2f(area.width - 20.f, 1.f));
    sep.setPosition(x0, y + 2.f);
    sep.setFillColor(sf::Color(90, 95, 120));
    d.draw(sep);
    texto(d, f, "Promedio", x0 + 8.f, y + 6.f, 14, sf::Color(255, 220, 120), true);
    std::string pr = sim.terminado() ? num(sim.promedioRetorno()) : "-";
    std::string pe = sim.terminado() ? num(sim.promedioEspera()) : "-";
    texto(d, f, pr, x0 + 4 * cw + 8.f, y + 6.f, 14, sf::Color(255, 220, 120), true);
    texto(d, f, pe, x0 + 5 * cw + 8.f, y + 6.f, 14, sf::Color(255, 220, 120), true);
}

// ---------------- Comparación ----------------
void PanelComparacion::dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                               const std::vector<ResultadoPolitica>& r) const {
    using namespace Vistas;
    panel(d, area.left, area.top, area.width, area.height);
    texto(d, f, "Comparación de promedios", area.left + 10, area.top + 6, 16, sf::Color::White, true);
    const float x = area.left + 12.f;
    texto(d, f, "Política", x, area.top + 30.f, 13, sf::Color(170, 175, 195), true);
    texto(d, f, "Retorno prom.", x + 120.f, area.top + 30.f, 13, sf::Color(170, 175, 195), true);
    texto(d, f, "Espera prom.", x + 250.f, area.top + 30.f, 13, sf::Color(170, 175, 195), true);

    if (r.empty()) {
        texto(d, f, "Ejecute una política para guardar sus promedios.", x, area.top + 56.f, 13,
              sf::Color(150, 155, 175));
        return;
    }
    const std::size_t desde = r.size() > 5 ? r.size() - 5 : 0;
    float y = area.top + 50.f;
    for (std::size_t i = desde; i < r.size(); ++i, y += 18.f) {
        texto(d, f, r[i].nombre, x, y, 14);
        texto(d, f, num(r[i].retorno), x + 120.f, y, 14);
        texto(d, f, num(r[i].espera), x + 250.f, y, 14);
    }
}

// ---------------- Dispositivo ----------------
void PanelDispositivo::dibujar(sf::RenderTarget& d, const sf::Font& f, sf::FloatRect area,
                               const InfoDispositivo& i) const {
    using namespace Vistas;
    panel(d, area.left, area.top, area.width, area.height);
    texto(d, f, "Dispositivo (en vivo)", area.left + 10, area.top + 6, 16, sf::Color::White, true);

    const sf::Color tenue(170, 175, 195);
    const float x1 = area.left + 12.f, x2 = area.left + 300.f;
    float y = area.top + 30.f;
    const float paso = 19.f;

    texto(d, f, "CPU: " + recortar(i.cpuNombre, 40), x1, y, 13); y += paso;
    texto(d, f, "Núcleos: " + std::to_string(i.nucleos) + " físicos | " + std::to_string(i.logicos) +
                " lógicos", x1, y, 13); y += paso;
    texto(d, f, "GPU: " + recortar(i.gpuNombre, 40), x1, y, 13); y += paso;
    texto(d, f, "VRAM dedicada: " + num(i.vramTotalMB) + " MB", x1, y, 13); y += paso;
    texto(d, f, "VRAM usada por la app: " + num(i.vramAppMB) + " MB", x1, y, 13, tenue);

    // Columna 2: usos con barras.
    y = area.top + 30.f;
    texto(d, f, "Uso CPU", x2, y, 13);
    barra(d, x2 + 68.f, y + 5.f, 70.f, 9.f, i.cpuUso / 100.0, sf::Color(52, 152, 219));
    texto(d, f, num(i.cpuUso) + "%", x2 + 146.f, y, 13); y += paso;

    texto(d, f, "Uso RAM", x2, y, 13);
    barra(d, x2 + 68.f, y + 5.f, 70.f, 9.f, i.ramPct / 100.0, sf::Color(46, 204, 113));
    texto(d, f, std::to_string(i.ramPct) + "%  (" + num(i.ramUsoGB) + "/" + num(i.ramTotalGB) + " GB)",
          x2 + 146.f, y, 13); y += paso;

    double usadoDisco = i.discoTotalGB - i.discoLibreGB;
    texto(d, f, "Disco C:", x2, y, 13);
    barra(d, x2 + 68.f, y + 5.f, 70.f, 9.f, i.discoTotalGB > 0 ? usadoDisco / i.discoTotalGB : 0,
          sf::Color(241, 196, 15));
    texto(d, f, "libre " + num(i.discoLibreGB) + "/" + num(i.discoTotalGB) + " GB", x2 + 146.f, y, 13); y += paso;

    texto(d, f, "Procesos del sistema: " + std::to_string(i.procesos) + " | Hilos: " +
                std::to_string(i.hilosSistema), x2, y, 13); y += paso;
    texto(d, f, "Este simulador: " + num(i.memProcesoMB) + " MB, " + std::to_string(i.hilosProceso) + " hilos",
          x2, y, 13, tenue);
}
