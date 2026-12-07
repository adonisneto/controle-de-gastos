#ifndef PERSISTENCIA_HPP
#define PERSISTENCIA_HPP

#include <string>

class ControleGastos;

class Persistencia {
public:
    enum ResultadoCarga {
        CARGA_OK,
        ARQUIVO_AUSENTE
    };

    Persistencia(const std::string& caminho);

    // Arquivo ausente significa primeira execução. Outros erros são lançados
    // como exceções para a interface decidir como reagir.
    ResultadoCarga carregar(ControleGastos& controle) const;
    void salvar(const ControleGastos& controle) const;
    std::string caminho() const;

private:
    std::string caminho_;
};

#endif
