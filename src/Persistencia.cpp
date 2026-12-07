
#include "Persistencia.hpp"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "ControleGastos.hpp"
#include "Data.hpp"
#include "Gasto.hpp"

namespace {

const char* CABECALHO = "# Controle de Gastos Pessoais - dados (v1)";

bool contemPontoEVirgula(const std::string& texto) {
    return texto.find(';') != std::string::npos;
}

bool interpretarInteiro(const std::string& texto, int& valor) {
    std::istringstream fluxo(texto);
    char sobra;
    if (!(fluxo >> valor)) {
        return false;
    }
    if (fluxo >> sobra) {
        return false;
    }
    return true;
}

bool interpretarNumero(const std::string& texto, double& valor) {
    if (texto.empty()) {
        return false;
    }
    if (texto.find(',') != std::string::npos) {
        return false;
    }
    std::istringstream fluxo(texto);
    char sobra;
    if (!(fluxo >> valor)) {
        return false;
    }
    if (fluxo >> sobra) {
        return false;
    }
    return true;
}

bool comecaCom(const std::string& texto, const std::string& prefixo) {
    return texto.compare(0, prefixo.size(), prefixo) == 0;
}

bool carregarCategoria(const std::string& linha, ControleGastos& controle,
                       std::map<int, std::string>& nomesPorCodigo) {
    std::string resto = linha.substr(2);
    std::string::size_type p1 = resto.find(';');
    if (p1 == std::string::npos) {
        return false;
    }
    std::string::size_type p2 = resto.find(';', p1 + 1);
    if (p2 == std::string::npos) {
        return false;
    }
    if (resto.find(';', p2 + 1) != std::string::npos) {
        return false;
    }

    std::string codigoTexto = resto.substr(0, p1);
    std::string limiteTexto = resto.substr(p1 + 1, p2 - (p1 + 1));
    std::string nome = resto.substr(p2 + 1);

    int codigo = 0;
    double limite = 0;
    if (!interpretarInteiro(codigoTexto, codigo) || codigo <= 0) {
        return false;
    }
    if (!interpretarNumero(limiteTexto, limite) || limite <= 0) {
        return false;
    }
    if (nome.empty() || contemPontoEVirgula(nome)) {
        return false;
    }
    if (nomesPorCodigo.find(codigo) != nomesPorCodigo.end()) {
        return false;
    }
    if (controle.existeCategoria(nome)) {
        return false;
    }
    if (!controle.definirLimite(nome, limite)) {
        return false;
    }

    nomesPorCodigo[codigo] = nome;
    return true;
}

bool carregarGasto(const std::string& linha, ControleGastos& controle,
                   const std::map<int, std::string>& nomesPorCodigo) {
    std::string resto = linha.substr(2);
    std::string::size_type p1 = resto.find(';');
    if (p1 == std::string::npos) {
        return false;
    }
    std::string::size_type p2 = resto.find(';', p1 + 1);
    if (p2 == std::string::npos) {
        return false;
    }
    std::string::size_type p3 = resto.find(';', p2 + 1);
    if (p3 == std::string::npos) {
        return false;
    }
    if (resto.find(';', p3 + 1) != std::string::npos) {
        return false;
    }

    std::string codigoTexto = resto.substr(0, p1);
    std::string valorTexto = resto.substr(p1 + 1, p2 - (p1 + 1));
    std::string dataTexto = resto.substr(p2 + 1, p3 - (p2 + 1));
    std::string descricao = resto.substr(p3 + 1);

    int codigo = 0;
    double valor = 0;
    if (!interpretarInteiro(codigoTexto, codigo) || codigo <= 0) {
        return false;
    }
    if (!interpretarNumero(valorTexto, valor) || valor <= 0) {
        return false;
    }

    Data data;
    if (!data.definir(dataTexto)) {
        return false;
    }
    if (descricao.empty() || contemPontoEVirgula(descricao)) {
        return false;
    }

    std::map<int, std::string>::const_iterator it = nomesPorCodigo.find(codigo);
    if (it == nomesPorCodigo.end()) {
        return false;
    }
    if (!controle.cadastrarGasto(descricao, valor, data, it->second)) {
        return false;
    }
    return true;
}

} // namespace

Persistencia::Persistencia(const std::string& caminho) : caminho_(caminho) {
}

std::string Persistencia::caminho() const {
    return caminho_;
}

Persistencia::ResultadoCarga Persistencia::carregar(
    ControleGastos& controle) const {
    std::FILE* arquivo = std::fopen(caminho_.c_str(), "r");
    if (arquivo == 0) {
        if (errno == ENOENT) {
            return ARQUIVO_AUSENTE;
        }
        return ERRO_ABERTURA;
    }
    std::fclose(arquivo);

    std::ifstream entrada(caminho_.c_str());
    if (!entrada.is_open()) {
        return ERRO_ABERTURA;
    }

    ControleGastos temporario;
    std::map<int, std::string> nomesPorCodigo;
    std::string linha;
    bool encontrouCabecalho = false;
    bool lendoCategorias = true;

    while (std::getline(entrada, linha)) {
        if (!linha.empty() && linha[linha.size() - 1] == '\r') {
            linha.erase(linha.size() - 1);
        }
        if (linha.empty()) {
            continue;
        }
        if (!encontrouCabecalho) {
            if (linha != CABECALHO) {
                return ERRO_FORMATO;
            }
            encontrouCabecalho = true;
            continue;
        }
        if (comecaCom(linha, "#")) {
            continue;
        }
        if (comecaCom(linha, "C;")) {
            if (!lendoCategorias) {
                return ERRO_FORMATO;
            }
            if (!carregarCategoria(linha, temporario, nomesPorCodigo)) {
                return ERRO_FORMATO;
            }
        } else if (comecaCom(linha, "G;")) {
            lendoCategorias = false;
            if (!carregarGasto(linha, temporario, nomesPorCodigo)) {
                return ERRO_FORMATO;
            }
        } else {
            return ERRO_FORMATO;
        }
    }

    if (!entrada.eof() && entrada.fail()) {
        return ERRO_ABERTURA;
    }
    if (!encontrouCabecalho) {
        return ERRO_FORMATO;
    }

    controle = temporario;
    return CARGA_OK;
}

bool Persistencia::salvar(const ControleGastos& controle) const {
    std::vector<Categoria> categorias = controle.categorias();
    std::map<std::string, int> codigos;

    for (std::vector<Categoria>::size_type i = 0; i < categorias.size(); ++i) {
        if (contemPontoEVirgula(categorias[i].nome())) {
            return false;
        }
        codigos[Gasto::normalizar(categorias[i].nome())] =
            static_cast<int>(i + 1);
    }

    std::vector<Gasto> gastos = controle.gastos();
    for (std::vector<Gasto>::size_type i = 0; i < gastos.size(); ++i) {
        if (contemPontoEVirgula(gastos[i].descricao())) {
            return false;
        }
        if (codigos.find(Gasto::normalizar(gastos[i].categoria())) ==
            codigos.end()) {
            return false;
        }
    }

    std::string temporario = caminho_ + ".tmp";
    std::ofstream saida(temporario.c_str());
    if (!saida.is_open()) {
        return false;
    }

    saida << CABECALHO << "\n";
    for (std::vector<Categoria>::size_type i = 0; i < categorias.size(); ++i) {
        saida << "C;" << (i + 1) << ";"
              << std::setprecision(17) << categorias[i].limite() << ";"
              << categorias[i].nome() << "\n";
        if (!saida.good()) {
            saida.close();
            std::remove(temporario.c_str());
            return false;
        }
    }

    for (std::vector<Gasto>::size_type i = 0; i < gastos.size(); ++i) {
        int codigo = codigos[Gasto::normalizar(gastos[i].categoria())];
        saida << "G;" << codigo << ";"
              << std::setprecision(17) << gastos[i].valor() << ";"
              << gastos[i].data().toString() << ";"
              << gastos[i].descricao() << "\n";
        if (!saida.good()) {
            saida.close();
            std::remove(temporario.c_str());
            return false;
        }
    }

    saida.close();
    if (saida.fail()) {
        std::remove(temporario.c_str());
        return false;
    }

    // No Linux, rename substitui o destino atomicamente.
    // Se falhar, o arquivo original permanece intacto.
    if (std::rename(temporario.c_str(), caminho_.c_str()) != 0) {
        std::remove(temporario.c_str());
        return false;
    }

    return true;
}
