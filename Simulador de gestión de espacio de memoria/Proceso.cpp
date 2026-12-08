#include "Proceso.h"

Proceso::Proceso(int idProc, int llegadaProc, int rafagaProc, int tamanoProc)
    : id(idProc),
      nombre(1, static_cast<char>('A' + idProc)),
      llegada(llegadaProc),
      rafaga(rafagaProc),
      restante(rafagaProc),
      inicio(-1),
      fin(-1),
      retorno(0),
      espera(0),
      tamano(tamanoProc),
      rechazado(false) {}

void Proceso::reiniciar() {
    restante = rafaga;
    inicio = -1;
    fin = -1;
    retorno = 0;
    espera = 0;
    rechazado = false;
}
