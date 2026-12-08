#include <exception>
#include <iostream>
#include "Aplicacion.h"

int main() {
    try {
        Aplicacion app;
        app.ejecutar();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
