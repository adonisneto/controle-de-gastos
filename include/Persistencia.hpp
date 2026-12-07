#ifndef PERSISTENCIA_HPP
#define PERSISTENCIA_HPP

#include <string>

class ControleGastos;

class Persistencia {
public:
    enum ResultadoCarga {
        CARGA_OK,
        ARQUIVO_AUSENTE,
        ERRO_ABERTURA,
        ERRO_FORMATO
    };

    Persistencia(const std::string& caminho);

    ResultadoCarga carregar(ControleGastos& controle) const;
    bool salvar(const ControleGastos& controle) const;
    std::string caminho() const;

private:
    std::string caminho_;
};

#endif
