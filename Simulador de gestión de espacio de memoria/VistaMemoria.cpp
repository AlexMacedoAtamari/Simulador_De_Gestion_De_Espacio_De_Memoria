#include "VistaMemoria.h"
#include <algorithm>
#include <cstdio>
#include "Vistas.h"

namespace {
const sf::Color BLANCO(235, 235, 240);
const sf::Color TENUE(170, 175, 195);
const sf::Color LIBRE(38, 42, 58);
const sf::Color C_OCUP(52, 152, 219), C_LIBRE(46, 204, 113), C_INT(230, 126, 34), C_EXT(231, 76, 60);
const int LLEGADA0[6] = {0, 0, 1, 2, 3, 4};
const int RAFAGA0[6] = {3, 6, 5, 4, 3, 3};
const int TAM0[6] = {280, 180, 300, 450, 130, 100};
const std::vector<std::vector<int>> PRESETS = {{100, 150, 200, 250, 300}, {200, 200, 200, 200, 200}, {250, 250, 500}};

void texto(sf::RenderTarget& d, const sf::Font& f, const std::string& s, float x, float y, unsigned t = 14,
           sf::Color c = BLANCO, bool b = false) { Vistas::texto(d, f, s, x, y, t, c, b); }

void textoDer(sf::RenderTarget& d, const sf::Font& f, const std::string& s, float xDer, float y, unsigned t,
              sf::Color c) {
    sf::Text tx(u8(s), f, t);
    tx.setFillColor(c);
    tx.setPosition(xDer - tx.getLocalBounds().width, y);
    d.draw(tx);
}

void textoCentro(sf::RenderTarget& d, const sf::Font& f, const std::string& s, sf::FloatRect r, unsigned t,
                 sf::Color c) {
    sf::Text tx(u8(s), f, t);
    tx.setFillColor(c);
    sf::FloatRect b = tx.getLocalBounds();
    if (b.width > r.width - 2) return;              // no cabe: se omite
    tx.setPosition(r.left + (r.width - b.width) / 2.f - b.left, r.top + (r.height - b.height) / 2.f - b.top);
    d.draw(tx);
}

void rect(sf::RenderTarget& d, float x, float y, float w, float h, sf::Color c) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(c);
    d.draw(r);
}

std::string kb(int v) { return std::to_string(v) + " KB"; }
std::string pct(double v) { char b[16]; std::snprintf(b, sizeof(b), "%.1f %%", v); return b; }
const char* NOMBRE_ESTADO[] = {"No llegó", "En espera", "En memoria", "Terminó", "No cabe"};
}

// ---------------- Configuración ----------------
void VistaMemoria::configurar(const sf::Font& fuente) {
    selPolitica_.configurar(fuente, {"FCFS  (no expulsiva)", "SPN  (no expulsiva)", "SJF  (expulsiva)",
                                     "SRTF  (expulsiva)", "RR - Round Robin  (expulsiva)"}, 20, 34, 310, 24, 3);
    selAjuste_.configurarHorizontal(fuente, {"Primer ajuste", "Mejor ajuste", "Peor ajuste"}, 20, 196, 100, 26, 5);
    selTipo_.configurarHorizontal(fuente, {"Particiones fijas", "Particiones dinámicas"}, 20, 248, 152, 26, 6);
    selTipo_.setSeleccion(1);                                   // dinámicas por defecto
    selPart_.configurar(fuente, {"100 · 150 · 200 · 250 · 300", "5 × 200", "250 · 250 · 500"}, 20, 282, 310, 22, 2);
    cTotal_.configurar(fuente, 240, 284, 1000, 200, 2000);
    cTotal_.setPaso(100);
    cQuantum_.configurar(fuente, 90, 366, 1, 1, 10);
    cNum_.configurar(fuente, 244, 366, 5, 1, MAX_PROC);
    cVel_.configurar(fuente, 240, 640, 1, 1, 5);
    for (int i = 0; i < MAX_PROC; ++i) {
        const float y = 414.f + i * 28.f;
        filas_[i].llegada.configurar(fuente, 40, y, LLEGADA0[i], 0, 30);
        filas_[i].rafaga.configurar(fuente, 140, y, RAFAGA0[i], 1, 20);
        filas_[i].tamano.configurar(fuente, 240, y, TAM0[i], 50, 1000);
        filas_[i].tamano.setPaso(50);
    }
    bIniciar_.configurar(fuente, "Iniciar", 20, 598, 95, 32);
    bPausa_.configurar(fuente, "Pausar", 122, 598, 95, 32);
    bReiniciar_.configurar(fuente, "Reiniciar", 224, 598, 95, 32);
    bAtras_.configurar(fuente, "<  Atrás", 1130, 14, 100, 26);
    bAdelante_.configurar(fuente, "Adelante  >", 1240, 14, 106, 26);
    construir();
    recalcularPrevista();
}

void VistaMemoria::construir() {
    cfg_.tipo = selTipo_.seleccion() == 0 ? TipoParticion::Fija : TipoParticion::Dinamica;
    cfg_.ajuste = static_cast<TipoAjuste>(selAjuste_.seleccion());
    cfg_.total = cTotal_.valor();
    cfg_.particiones = PRESETS[selPart_.seleccion()];
    procs_.clear();
    for (int i = 0; i < cNum_.valor(); ++i)
        procs_.push_back(Proceso(i, filas_[i].llegada.valor(), filas_[i].rafaga.valor(), filas_[i].tamano.valor()));
}

void VistaMemoria::recalcularPrevista() {
    construir();
    Simulador tmp;
    tmp.iniciarConMemoria(procs_, static_cast<TipoPolitica>(selPolitica_.seleccion()), cQuantum_.valor(), cfg_);
    tmp.ejecutarCompleto();
    columnas_ = std::max<int>(static_cast<int>(tmp.instantaneas().size()), 1);
}

void VistaMemoria::reiniciar() {
    sim_.reiniciar();
    estado_ = Estado::Configuracion;
    acum_ = 0.f;
    bPausa_.setTexto("Pausar");
}

void VistaMemoria::datosCambiaron() { reiniciar(); recalcularPrevista(); }

void VistaMemoria::iniciar() {
    construir();
    sim_.iniciarConMemoria(procs_, static_cast<TipoPolitica>(selPolitica_.seleccion()), cQuantum_.valor(), cfg_);
    recalcularPrevista();
    estado_ = Estado::Ejecutando;
    bPausa_.setTexto("Pausar");
    acum_ = 0.f;
    avanzar();
}

void VistaMemoria::avanzar() {
    sim_.paso();
    if (sim_.terminado()) estado_ = Estado::Terminado;
}

void VistaMemoria::pausar() {
    if (estado_ == Estado::Ejecutando) { estado_ = Estado::Pausado; bPausa_.setTexto("Reanudar"); acum_ = 0.f; }
}

void VistaMemoria::clic(sf::Vector2f pos) {
    cVel_.clic(pos);
    if (editable()) {
        bool cambio = false;
        cambio |= selPolitica_.clic(pos);
        cambio |= selAjuste_.clic(pos);
        cambio |= selTipo_.clic(pos);
        if (cfg_.tipo == TipoParticion::Fija) cambio |= selPart_.clic(pos); else cambio |= cTotal_.clic(pos);
        cambio |= cQuantum_.clic(pos);
        cambio |= cNum_.clic(pos);
        for (int i = 0; i < cNum_.valor(); ++i)
            cambio |= filas_[i].llegada.clic(pos) | filas_[i].rafaga.clic(pos) | filas_[i].tamano.clic(pos);
        if (cambio) datosCambiaron();
        if (bIniciar_.contiene(pos)) iniciar();
    }
    if (bPausa_.contiene(pos)) {
        if (estado_ == Estado::Ejecutando) pausar();
        else if (estado_ == Estado::Pausado) { estado_ = Estado::Ejecutando; bPausa_.setTexto("Pausar"); }
    }
    if (bReiniciar_.contiene(pos) && estado_ != Estado::Configuracion) reiniciar();
    if (bAdelante_.contiene(pos) && puedeAdelantar()) { pausar(); avanzar(); }
    if (bAtras_.contiene(pos) && puedeRetroceder()) {
        estado_ = Estado::Pausado; bPausa_.setTexto("Reanudar"); acum_ = 0.f;
        sim_.retroceder();
    }
}

void VistaMemoria::actualizar(float dt) {
    if (estado_ != Estado::Ejecutando) return;
    acum_ += dt;
    const float intervalo = 1.f / static_cast<float>(cVel_.valor());
    while (estado_ == Estado::Ejecutando && acum_ >= intervalo) { acum_ -= intervalo; avanzar(); }
}

Instantanea VistaMemoria::actual() const {
    if (sim_.iniciado() && !sim_.instantaneas().empty()) return sim_.instantaneas().back();
    Instantanea s = instantaneaVacia(cfg_, static_cast<int>(procs_.size()));
    std::unique_ptr<GestorMemoria> g = crearGestor(cfg_);
    for (const Proceso& p : procs_)
        if (p.tamano > g->capacidadMaxima()) s.estado[p.id] = MemNoCabe;
    return s;
}

// ---------------- Dibujo ----------------
void VistaMemoria::dibujarControles(sf::RenderTarget& d, const sf::Font& f) {
    const bool ed = editable();
    Vistas::panel(d, 10, 10, 330, 700);
    texto(d, f, "Política de planificación", 20, 12, 15, sf::Color::White, true);
    selPolitica_.dibujar(d, ed);
    texto(d, f, "Política de memoria", 20, 176, 14, sf::Color::White, true);
    selAjuste_.dibujar(d, ed);
    texto(d, f, "Tipo de particiones", 20, 228, 14, sf::Color::White, true);
    selTipo_.dibujar(d, ed);
    if (cfg_.tipo == TipoParticion::Fija) {
        selPart_.dibujar(d, ed);
    } else {
        texto(d, f, "Memoria total (KB):", 20, 288, 14, BLANCO);
        cTotal_.dibujar(d, ed);
    }
    texto(d, f, "Quantum:", 20, 370, 14, BLANCO);
    cQuantum_.dibujar(d, ed);
    texto(d, f, "Proc.:", 192, 370, 14, BLANCO);
    cNum_.dibujar(d, ed);
    texto(d, f, "Llegada", 56, 394, 12, TENUE, true);
    texto(d, f, "Ejecución", 152, 394, 12, TENUE, true);
    texto(d, f, "Tamaño KB", 250, 394, 12, TENUE, true);
    for (int i = 0; i < cNum_.valor(); ++i) {
        texto(d, f, std::string(1, static_cast<char>('A' + i)), 22, 416.f + i * 28.f, 16, Vistas::colorProceso(i), true);
        filas_[i].llegada.dibujar(d, ed);
        filas_[i].rafaga.dibujar(d, ed);
        filas_[i].tamano.dibujar(d, ed);
    }
    bIniciar_.setHabilitado(ed);
    bPausa_.setHabilitado(estado_ == Estado::Ejecutando || estado_ == Estado::Pausado);
    bReiniciar_.setHabilitado(estado_ != Estado::Configuracion);
    bIniciar_.dibujar(d); bPausa_.dibujar(d); bReiniciar_.dibujar(d);
    texto(d, f, "Velocidad (x1 = 1 s):", 20, 644, 13, BLANCO);
    cVel_.dibujar(d, true);
    const char* nom[] = {"Configuración", "Ejecutando", "Pausado", "Terminado"};
    texto(d, f, std::string("Estado: ") + nom[static_cast<int>(estado_)], 20, 676, 13, sf::Color::White, true);
    if (sim_.iniciado()) {
        std::string cpu = "libre";
        if (!sim_.gantt().empty() && sim_.gantt().back() >= 0 && !sim_.terminado())
            cpu = sim_.procesos()[sim_.gantt().back()].nombre;
        texto(d, f, "Tiempo: " + std::to_string(sim_.tiempo()) + "   En CPU: " + cpu, 20, 692, 12, BLANCO);
    }
}

void VistaMemoria::dibujarMapa(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const {
    Vistas::panel(d, a.left, a.top, a.width, a.height);
    const std::string pol = sim_.iniciado() ? sim_.nombrePolitica() : std::string();
    texto(d, f, "Mapa de memoria en t = " + std::to_string(s.tiempo) + "    (" +
                    crearAjuste(cfg_.ajuste)->nombre() + " · " +
                    (cfg_.tipo == TipoParticion::Fija ? "particiones fijas" : "particiones dinámicas") + " · " +
                    std::to_string(s.ind.total) + " KB)", a.left + 14, a.top + 8, 15, sf::Color::White, true);
    const float x0 = a.left + 16, w = a.width - 32, y0 = a.top + 40, h = 54;
    const float esc = w / std::max(1, s.ind.total);
    for (const Bloque& b : s.bloques) {
        const float bx = x0 + b.inicio * esc, bw = b.tamano * esc;
        rect(d, bx, y0, bw, h, b.libre() ? LIBRE : Vistas::colorProceso(b.proceso));
        if (!b.libre() && b.tamano > b.usado)                   // fragmentación interna
            rect(d, bx + b.usado * esc, y0, (b.tamano - b.usado) * esc, h, sf::Color(15, 15, 25, 190));
        sf::RectangleShape borde(sf::Vector2f(bw, h));
        borde.setPosition(bx, y0); borde.setFillColor(sf::Color::Transparent);
        borde.setOutlineThickness(-1.f); borde.setOutlineColor(sf::Color(10, 10, 18));
        d.draw(borde);
        const std::string et = b.libre() ? "libre " + std::to_string(b.tamano)
                                         : std::string(1, static_cast<char>('A' + b.proceso)) + " " + std::to_string(b.usado);
        textoCentro(d, f, et, sf::FloatRect(bx, y0, b.libre() ? bw : b.usado * esc, h), 13,
                    b.libre() ? TENUE : sf::Color(15, 15, 25));
        if (!b.libre() && b.tamano > b.usado)
            textoCentro(d, f, "int " + std::to_string(b.tamano - b.usado),
                        sf::FloatRect(bx + b.usado * esc, y0, (b.tamano - b.usado) * esc, h), 11, sf::Color(240, 170, 90));
    }
    // Regla de direcciones.
    const int marcas = 10;
    for (int i = 0; i <= marcas; ++i) {
        const int dir = s.ind.total * i / marcas;
        const float px = x0 + dir * esc;
        rect(d, px, y0 + h, 1, 5, TENUE);
        texto(d, f, std::to_string(dir), px - (i == marcas ? 22.f : (i == 0 ? 0.f : 10.f)), y0 + h + 6, 11, TENUE);
    }
    std::string cola;
    for (int id : s.esperando) cola += (cola.empty() ? "" : "  →  ") + std::string(1, static_cast<char>('A' + id)) + "(" + std::to_string(procs_.empty() || id >= (int)procs_.size() ? 0 : procs_[id].tamano) + ")";
    texto(d, f, "Cola de espera de memoria: " + (cola.empty() ? std::string("vacía") : cola), a.left + 14, a.top + 122, 13, BLANCO);
    // Leyenda
    float lx = a.left + 560;
    rect(d, lx, a.top + 126, 12, 12, sf::Color(15, 15, 25)); texto(d, f, "frag. interna", lx + 16, a.top + 122, 12, TENUE);
    rect(d, lx + 110, a.top + 126, 12, 12, LIBRE); texto(d, f, "hueco libre", lx + 126, a.top + 122, 12, TENUE);
    rect(d, lx + 216, a.top + 126, 12, 12, Vistas::colorProceso(0)); texto(d, f, "proceso (color = proceso)", lx + 232, a.top + 122, 12, TENUE);
}

void VistaMemoria::dibujarHistorial(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const {
    Vistas::panel(d, a.left, a.top, a.width, a.height);
    texto(d, f, "Historial de la memoria (tiempo × dirección)", a.left + 14, a.top + 8, 15, sf::Color::White, true);
    const float x0 = a.left + 56, y0 = a.top + 56, w = a.width - 56 - 16, h = a.height - 56 - 70;
    const int total = std::max(1, s.ind.total);
    const float cw = w / columnas_;
    rect(d, x0, y0, w, h, sf::Color(22, 24, 34));
    const std::vector<Instantanea> vacio;
    const std::vector<Instantanea>& hist = sim_.iniciado() ? sim_.instantaneas() : vacio;
    for (std::size_t i = 0; i < hist.size() && static_cast<int>(i) < columnas_; ++i) {
        const Instantanea& sn = hist[i];
        const float cx = x0 + i * cw;
        for (const Bloque& b : sn.bloques) {
            const float by = y0 + static_cast<float>(b.inicio) / total * h, bh = static_cast<float>(b.tamano) / total * h;
            rect(d, cx, by, cw, bh, b.libre() ? LIBRE : Vistas::colorProceso(b.proceso));
            if (!b.libre() && b.tamano > b.usado) {
                const float fh = static_cast<float>(b.tamano - b.usado) / total * h;
                rect(d, cx, by + bh - fh, cw, fh, sf::Color(15, 15, 25, 190));
            }
            if (!b.libre() && cw >= 16 && bh >= 14)
                textoCentro(d, f, std::string(1, static_cast<char>('A' + b.proceso)), sf::FloatRect(cx, by, cw, bh * (static_cast<float>(b.usado) / b.tamano)), 12, sf::Color(15, 15, 25));
            rect(d, cx, by, cw, 1, sf::Color(10, 10, 18));
        }
        if (sn.ind.fragExterna > 0) rect(d, cx + 1, y0 - 9, cw - 2, 6, C_EXT);        // marca de frag. externa
    }
    // Columna actual
    if (!hist.empty()) {
        sf::RectangleShape r(sf::Vector2f(cw, h));
        r.setPosition(x0 + (hist.size() - 1) * cw, y0);
        r.setFillColor(sf::Color::Transparent); r.setOutlineThickness(2.f); r.setOutlineColor(sf::Color::White);
        d.draw(r);
    }
    // Ejes
    for (int i = 0; i <= 4; ++i) {
        const int dir = total * i / 4;
        const float py = y0 + static_cast<float>(dir) / total * h;
        rect(d, x0 - 4, py, 4, 1, TENUE);
        textoDer(d, f, std::to_string(dir), x0 - 8, py - 8, 11, TENUE);
    }
    const int t0 = sim_.iniciado() ? sim_.inicioTiempo() : 0;
    const int salto = cw < 22 ? 2 : 1;
    for (int i = 0; i < columnas_; i += salto)
        texto(d, f, std::to_string(t0 + i), x0 + i * cw + cw / 2 - 5, y0 + h + 4, 11, TENUE);
    texto(d, f, "Tiempo", x0 + w / 2 - 20, y0 + h + 20, 12, BLANCO);
    texto(d, f, "KB", a.left + 14, y0 - 4, 12, BLANCO);
    rect(d, a.left + 14, a.top + a.height - 24, 12, 8, C_EXT);
    texto(d, f, "= fragmentación externa en ese instante", a.left + 30, a.top + a.height - 30, 12, TENUE);
}

void VistaMemoria::dibujarIndicadores(sf::RenderTarget& d, const sf::Font& f, const Instantanea& s, sf::FloatRect a) const {
    Vistas::panel(d, a.left, a.top, a.width, a.height);
    const IndicadoresMemoria& m = s.ind;
    texto(d, f, "Indicadores en t = " + std::to_string(s.tiempo), a.left + 14, a.top + 8, 15, sf::Color::White, true);
    struct Fila { const char* nom; int v; sf::Color c; bool sangria; };
    const Fila fs[] = {{"Memoria total", m.total, TENUE, false}, {"Ocupada", m.ocupado, C_OCUP, false},
                       {"  usada por procesos", m.procesosKB, C_OCUP, true}, {"  frag. interna", m.fragInterna, C_INT, true},
                       {"Libre", m.libre, C_LIBRE, false}, {"Frag. externa", m.fragExterna, C_EXT, false}};
    float y = a.top + 38;
    for (const Fila& r : fs) {
        texto(d, f, r.nom, a.left + 14, y, 13, r.sangria ? TENUE : BLANCO);
        textoDer(d, f, kb(r.v), a.left + 250, y, 13, BLANCO);
        textoDer(d, f, pct(m.pct(r.v)), a.left + a.width - 14, y, 13, r.c);
        Vistas::barra(d, a.left + 14, y + 19, a.width - 28, 6, m.pct(r.v) / 100.0, r.c);
        y += 32;
    }
    texto(d, f, "Huecos libres: " + std::to_string(m.huecos) + "     Hueco mayor: " + kb(m.huecoMayor), a.left + 14, y, 13, BLANCO);
    y += 18;
    if (m.esperaId >= 0)
        texto(d, f, Vistas::recortar(std::string(1, static_cast<char>('A' + m.esperaId)) + " (" + kb(m.esperaTam) + ") espera: libre " + kb(m.libre) + ", hueco mayor " + kb(m.huecoMayor), 60), a.left + 14, y, 11, sf::Color(240, 130, 120));
    y += 22;
    // Tabla de procesos
    texto(d, f, "Proc", a.left + 14, y, 12, TENUE, true);
    texto(d, f, "Tamaño", a.left + 60, y, 12, TENUE, true);
    texto(d, f, "Estado", a.left + 130, y, 12, TENUE, true);
    texto(d, f, "Ubicación", a.left + 230, y, 12, TENUE, true);
    y += 18;
    for (std::size_t i = 0; i < procs_.size(); ++i) {
        const int e = i < s.estado.size() ? s.estado[i] : MemNoLlego;
        texto(d, f, procs_[i].nombre, a.left + 14, y, 13, Vistas::colorProceso(static_cast<int>(i)), true);
        texto(d, f, kb(procs_[i].tamano), a.left + 60, y, 12, BLANCO);
        texto(d, f, NOMBRE_ESTADO[e], a.left + 130, y, 12, e == MemNoCabe ? C_EXT : BLANCO);
        std::string ub = "-";
        for (const Bloque& b : s.bloques)
            if (b.proceso == static_cast<int>(i)) ub = std::to_string(b.inicio) + "–" + std::to_string(b.inicio + b.tamano);
        texto(d, f, ub, a.left + 230, y, 12, BLANCO);
        y += 19;
    }
    if (sim_.terminado())
        texto(d, f, "Prom. retorno: " + Vistas::num(sim_.promedioRetorno()) + "   Prom. espera: " + Vistas::num(sim_.promedioEspera()),
              a.left + 14, a.top + a.height - 22, 12, sf::Color::White);
}

void VistaMemoria::dibujar(sf::RenderTarget& d, const sf::Font& f) {
    dibujarControles(d, f);
    const Instantanea s = actual();
    dibujarMapa(d, f, s, sf::FloatRect(350, 50, 1006, 150));
    dibujarHistorial(d, f, s, sf::FloatRect(350, 210, 590, 500));
    dibujarIndicadores(d, f, s, sf::FloatRect(950, 210, 406, 500));
    bAtras_.setHabilitado(puedeRetroceder());
    bAdelante_.setHabilitado(puedeAdelantar());
    bAtras_.dibujar(d);
    bAdelante_.dibujar(d);
}
