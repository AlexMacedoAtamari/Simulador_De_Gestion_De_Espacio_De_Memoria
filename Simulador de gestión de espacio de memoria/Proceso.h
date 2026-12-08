#pragma once
#include <string>

// Representa un proceso del sistema operativo simulado.
class Proceso {
public:
    Proceso(int idProc = 0, int llegadaProc = 0, int rafagaProc = 1, int tamanoProc = 0);

    void reiniciar();                       // Restaura los datos de ejecución
    bool finalizado() const { return fin >= 0; }

    int id;               // Índice (0 = A, 1 = B, ...)
    std::string nombre;   // "A", "B", ...
    int llegada;          // Tiempo de llegada
    int rafaga;           // Tiempo de ejecución (ráfaga de CPU)
    int restante;         // Tiempo que le falta
    int inicio;           // Primer instante en CPU (-1 si aún no ejecuta)
    int fin;              // Tiempo de finalización (-1 si no terminó)
    int retorno;          // fin - llegada
    int espera;           // retorno - ráfaga
    int tamano;           // Memoria que necesita en KB (solo la usa la simulación de memoria; 0 = sin dato)
    bool rechazado;       // true si no cabe nunca en la memoria (no se ejecuta)
};
