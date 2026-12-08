#include "Aplicacion.h"
#include <algorithm>
#include <stdexcept>

namespace {
const sf::Color BLANCO(235, 235, 240);
const sf::Color TENUE(170, 175, 195);

// Valores por defecto de los procesos A..D (clásico de ejemplo).
const int LLEGADA0[4] = {0, 1, 2, 3};
const int RAFAGA0[4] = {5, 3, 8, 6};
}

Aplicacion::Aplicacion()
    : ventana_(sf::VideoMode(1366, 720), u8("Simulador de planificación de procesos"),
               sf::Style::Titlebar | sf::Style::Close) {
    ventana_.setFramerateLimit(60);

    if (!fuente_.loadFromFile("C:/Windows/Fonts/segoeui.ttf") &&
        !fuente_.loadFromFile("C:/Windows/Fonts/arial.ttf"))
        throw std::runtime_error("No se pudo cargar una fuente de C:/Windows/Fonts");

    selPolitica_.configurar(fuente_,
                            {"FCFS  (no expulsiva)", "SPN  (no expulsiva)", "SJF  (expulsiva)",
                             "SRTF  (expulsiva)", "RR - Round Robin  (expulsiva)"},
                            20, 40, 310, 28, 4);

    cQuantum_.configurar(fuente_, 240, 206, 1, 1, 10);   // quantum por defecto = 1
    cNumProc_.configurar(fuente_, 240, 238, 4, 1, MAX_PROC);
    cVel_.configurar(fuente_, 240, 584, 1, 1, 5);        // 1 unidad = 1 s (x1)

    for (int i = 0; i < MAX_PROC; ++i) {
        const float y = 294.f + i * 30.f;
        int ll = i < 4 ? LLEGADA0[i] : i;
        int ra = i < 4 ? RAFAGA0[i] : 4;
        filas_[i].llegada.configurar(fuente_, 128, y, ll, 0, 30);
        filas_[i].rafaga.configurar(fuente_, 238, y, ra, 1, 20);
    }

    bIniciar_.configurar(fuente_, "Iniciar", 20, 542, 95, 32);
    bPausa_.configurar(fuente_, "Pausar", 122, 542, 95, 32);
    bReiniciar_.configurar(fuente_, "Reiniciar", 224, 542, 95, 32);

    // Paso a paso: arriba a la derecha del panel del diagrama de Gantt.
    bAtras_.configurar(fuente_, "<  Atrás", 1130, 14, 100, 26);
    bAdelante_.configurar(fuente_, "Adelante  >", 1240, 14, 106, 26);

    // Pestañas (arriba, en el centro de la zona derecha).
    bTabPlan_.configurar(fuente_, "Planificación", 640, 14, 130, 26);
    bTabFil_.configurar(fuente_, "Filósofos comensales", 778, 14, 190, 26);
    bTabMem_.configurar(fuente_, "Memoria", 976, 14, 100, 26);
    vistaFil_.configurar(fuente_);
    vistaMem_.configurar(fuente_);

    construirProcesosConfig();
    recalcularPrevista();
}

// ---------------- Lógica ----------------
void Aplicacion::construirProcesosConfig() {
    procsConfig_.clear();
    for (int i = 0; i < numProc_; ++i)
        procsConfig_.push_back(Proceso(i, filas_[i].llegada.valor(), filas_[i].rafaga.valor()));
}

void Aplicacion::recalcularPrevista() {
    construirProcesosConfig();
    Simulador tmp;
    tmp.iniciar(procsConfig_, politicaActual(), cQuantum_.valor());
    tmp.ejecutarCompleto();
    columnasPrevistas_ = std::max<int>(static_cast<int>(tmp.gantt().size()), 1);
}

void Aplicacion::ajustarNumProcesos() {
    numProc_ = cNumProc_.valor();
}

void Aplicacion::reiniciarSimulacion() {
    sim_.reiniciar();
    estado_ = Estado::Configuracion;
    acumulado_ = 0.f;
    bPausa_.setTexto("Pausar");
}

void Aplicacion::datosCambiaron() {
    comparacion_.clear();      // los promedios guardados ya no corresponden a estos datos
    reiniciarSimulacion();
    recalcularPrevista();
}

void Aplicacion::iniciar() {
    construirProcesosConfig();
    sim_.iniciar(procsConfig_, politicaActual(), cQuantum_.valor());
    recalcularPrevista();
    columnasSim_ = columnasPrevistas_;
    estado_ = Estado::Ejecutando;
    bPausa_.setTexto("Pausar");
    acumulado_ = 0.f;
    avanzar();                 // primera unidad de tiempo de inmediato
}

void Aplicacion::avanzar() {
    sim_.paso();
    if (sim_.terminado()) {
        estado_ = Estado::Terminado;
        guardarComparacion();
    }
}

void Aplicacion::pausarSimulacion() {
    estado_ = Estado::Pausado;
    bPausa_.setTexto("Reanudar");
    acumulado_ = 0.f;
}

void Aplicacion::adelantarPaso() {
    if (!puedeAdelantar()) return;
    pausarSimulacion();            // al dar pasos manuales la simulación queda en pausa
    avanzar();                     // si era el último paso, avanzar() pasa a Terminado y guarda el promedio
}

void Aplicacion::retrocederPaso() {
    if (!puedeRetroceder()) return;
    pausarSimulacion();            // también desde Terminado: vuelve a Pausado
    sim_.retroceder();
}

void Aplicacion::guardarComparacion() {
    ResultadoPolitica r;
    r.nombre = sim_.nombrePolitica();
    r.retorno = sim_.promedioRetorno();
    r.espera = sim_.promedioEspera();
    for (ResultadoPolitica& e : comparacion_) {
        if (e.nombre == r.nombre) { e = r; return; }
    }
    comparacion_.push_back(r);
}

void Aplicacion::manejarClic(sf::Vector2f pos) {
    if (bTabPlan_.contiene(pos)) { vistaMem_.pausar(); pantalla_ = Pantalla::Planificacion; return; }
    if (bTabFil_.contiene(pos)) {
        if (estado_ == Estado::Ejecutando) pausarSimulacion();   // la planificación no corre en segundo plano
        vistaMem_.pausar();
        pantalla_ = Pantalla::Filosofos;
        return;
    }
    if (bTabMem_.contiene(pos)) {
        if (estado_ == Estado::Ejecutando) pausarSimulacion();
        pantalla_ = Pantalla::Memoria;
        return;
    }
    if (pantalla_ == Pantalla::Filosofos) { vistaFil_.clic(pos); return; }
    if (pantalla_ == Pantalla::Memoria) { vistaMem_.clic(pos); return; }

    cVel_.clic(pos);                       // la velocidad siempre se puede cambiar

    if (editable()) {
        if (selPolitica_.clic(pos)) recalcularPrevista();
        if (cQuantum_.clic(pos)) recalcularPrevista();
        if (cNumProc_.clic(pos)) {
            int anterior = numProc_;
            ajustarNumProcesos();
            // Los procesos nuevos arrancan con valores razonables.
            for (int i = anterior; i < numProc_; ++i) {
                filas_[i].llegada.setValor(i);
                filas_[i].rafaga.setValor(4);
            }
            datosCambiaron();
        }
        for (int i = 0; i < numProc_; ++i) {
            if (filas_[i].llegada.clic(pos) || filas_[i].rafaga.clic(pos)) {
                datosCambiaron();
                break;
            }
        }
        if (bIniciar_.contiene(pos)) iniciar();
    }

    if (bPausa_.contiene(pos)) {
        if (estado_ == Estado::Ejecutando) { estado_ = Estado::Pausado; bPausa_.setTexto("Reanudar"); }
        else if (estado_ == Estado::Pausado) { estado_ = Estado::Ejecutando; bPausa_.setTexto("Pausar"); }
    }
    if (bReiniciar_.contiene(pos) && estado_ != Estado::Configuracion) reiniciarSimulacion();

    if (bAdelante_.contiene(pos)) adelantarPaso();
    if (bAtras_.contiene(pos)) retrocederPaso();
}

void Aplicacion::actualizar() {
    float dt = reloj_.restart().asSeconds();
    if (dt > 0.5f) dt = 0.5f;              // evita saltos si la ventana se congela

    if (pantalla_ == Pantalla::Memoria) vistaMem_.actualizar(dt);

    if (estado_ == Estado::Ejecutando) {
        acumulado_ += dt;
        const float intervalo = 1.f / static_cast<float>(cVel_.valor());   // 1 s por unidad en x1
        while (estado_ == Estado::Ejecutando && acumulado_ >= intervalo) {
            acumulado_ -= intervalo;
            avanzar();
        }
    }

    acumInfo_ += dt;
    if (acumInfo_ >= 1.f) {
        acumInfo_ = 0.f;
        info_.actualizar();
    }

    if (!sim_.iniciado()) construirProcesosConfig();
}

void Aplicacion::ejecutar() {
    while (ventana_.isOpen()) {
        sf::Event e;
        while (ventana_.pollEvent(e)) {
            if (e.type == sf::Event::Closed) ventana_.close();
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
                manejarClic(sf::Vector2f(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y)));
        }
        actualizar();
        dibujar();
    }
}

// ---------------- Dibujo ----------------
void Aplicacion::dibujarConfiguracion() {
    using namespace Vistas;
    const bool ed = editable();
    panel(ventana_, 10, 10, 330, 700);
    texto(ventana_, fuente_, "Política de planificación", 20, 14, 16, sf::Color::White, true);
    selPolitica_.dibujar(ventana_, ed);

    texto(ventana_, fuente_, "Quantum (solo RR):", 20, 210, 14, BLANCO);
    cQuantum_.dibujar(ventana_, ed);
    texto(ventana_, fuente_, "Cantidad de procesos:", 20, 242, 14, BLANCO);
    cNumProc_.dibujar(ventana_, ed);

    texto(ventana_, fuente_, "Proceso", 20, 270, 13, TENUE, true);
    texto(ventana_, fuente_, "T. llegada", 134, 270, 13, TENUE, true);
    texto(ventana_, fuente_, "T. ejecución", 238, 270, 13, TENUE, true);
    for (int i = 0; i < numProc_; ++i) {
        texto(ventana_, fuente_, std::string(1, static_cast<char>('A' + i)), 44, 296.f + i * 30.f, 16,
              colorProceso(i), true);
        filas_[i].llegada.dibujar(ventana_, ed);
        filas_[i].rafaga.dibujar(ventana_, ed);
    }

    bIniciar_.setHabilitado(ed);
    bPausa_.setHabilitado(estado_ == Estado::Ejecutando || estado_ == Estado::Pausado);
    bReiniciar_.setHabilitado(estado_ != Estado::Configuracion);
    bIniciar_.dibujar(ventana_);
    bPausa_.dibujar(ventana_);
    bReiniciar_.dibujar(ventana_);

    texto(ventana_, fuente_, "Velocidad (x1 = 1 s por unidad):", 20, 588, 13, BLANCO);
    cVel_.dibujar(ventana_, true);

    // Estado de la simulación.
    const char* nombresEstado[] = {"Configuración", "Ejecutando", "Pausado", "Terminado"};
    texto(ventana_, fuente_, std::string("Estado: ") + nombresEstado[static_cast<int>(estado_)], 20, 624, 14,
          sf::Color::White, true);
    if (sim_.iniciado()) {
        texto(ventana_, fuente_, "Tiempo actual: " + std::to_string(sim_.tiempo()), 20, 644, 14, BLANCO);
        std::string cpu = sim_.actual() >= 0 ? sim_.procesos()[sim_.actual()].nombre : "libre";
        texto(ventana_, fuente_, "En CPU: " + cpu, 20, 662, 14, BLANCO);
        std::string cola;
        for (int id : sim_.listos()) cola += (cola.empty() ? "" : ", ") + sim_.procesos()[id].nombre;
        texto(ventana_, fuente_, "Cola de listos: " + (cola.empty() ? std::string("vacía") : cola), 20, 680, 14,
              BLANCO);
    }
    texto(ventana_, fuente_, "Nota: SJF expulsiva se comporta igual que SRTF.", 20, 696, 11, TENUE);
}

void Aplicacion::dibujar() {
    ventana_.clear(sf::Color(22, 24, 34));
    bTabPlan_.setSeleccionado(pantalla_ == Pantalla::Planificacion);
    bTabFil_.setSeleccionado(pantalla_ == Pantalla::Filosofos);
    bTabMem_.setSeleccionado(pantalla_ == Pantalla::Memoria);

    if (pantalla_ == Pantalla::Memoria) {
        vistaMem_.dibujar(ventana_, fuente_);
        bTabPlan_.dibujar(ventana_); bTabFil_.dibujar(ventana_); bTabMem_.dibujar(ventana_);
        ventana_.display();
        return;
    }

    if (pantalla_ == Pantalla::Filosofos) {
        vistaFil_.dibujar(ventana_, fuente_);
        bTabPlan_.dibujar(ventana_);
        bTabFil_.dibujar(ventana_);
        bTabMem_.dibujar(ventana_);
        ventana_.display();
        return;
    }
    dibujarConfiguracion();

    // Mientras no hay simulación se muestran los procesos configurados.
    const std::vector<Proceso>& procs = sim_.iniciado() ? sim_.procesos() : procsConfig_;
    const int columnas = std::max(sim_.iniciado() ? columnasSim_ : columnasPrevistas_, 1);

    gantt_.dibujar(ventana_, fuente_, sf::FloatRect(350, 10, 1006, 290), procs, sim_, columnas);
    bAtras_.setHabilitado(puedeRetroceder());
    bAdelante_.setHabilitado(puedeAdelantar());
    bAtras_.dibujar(ventana_);
    bAdelante_.dibujar(ventana_);
    tabla_.dibujar(ventana_, fuente_, sf::FloatRect(350, 310, 1006, 240), procs, sim_);
    panelComp_.dibujar(ventana_, fuente_, sf::FloatRect(350, 560, 380, 150), comparacion_);
    panelDisp_.dibujar(ventana_, fuente_, sf::FloatRect(740, 560, 616, 150), info_.info());
    bTabPlan_.dibujar(ventana_);
    bTabFil_.dibujar(ventana_);
    bTabMem_.dibujar(ventana_);

    ventana_.display();
}
