#include "interface.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        executar();
    } catch (const std::exception& erro) {
        std::cerr << "Erro inesperado: " << erro.what() << std::endl;
        return 1;
    }
    return 0;
}
