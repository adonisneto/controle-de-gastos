#include "Persistencia.hpp"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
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
        throw std::runtime_error("Não foi possível abrir o arquivo de dados.");
    }
    std::fclose(arquivo);

    std::ifstream entrada(caminho_.c_str());
    if (!entrada.is_open()) {
        throw std::runtime_error("Não foi possível ler o arquivo de dados.");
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
                throw std::runtime_error("Cabeçalho inválido no arquivo de dados.");
            }
            encontrouCabecalho = true;
            continue;
        }
        if (comecaCom(linha, "#")) {
            continue;
        }
        if (comecaCom(linha, "C;")) {
            if (!lendoCategorias) {
                throw std::runtime_error("Categoria inválida no arquivo de dados.");
            }
            if (!carregarCategoria(linha, temporario, nomesPorCodigo)) {
                throw std::runtime_error("Categoria inválida no arquivo de dados.");
            }
        } else if (comecaCom(linha, "G;")) {
            lendoCategorias = false;
            if (!carregarGasto(linha, temporario, nomesPorCodigo)) {
                throw std::runtime_error("Gasto inválido no arquivo de dados.");
            }
        } else {
            throw std::runtime_error("Registro desconhecido no arquivo de dados.");
        }
    }

    if (!entrada.eof() && entrada.fail()) {
        throw std::runtime_error("Falha durante a leitura do arquivo de dados.");
    }
    if (!encontrouCabecalho) {
        throw std::runtime_error("O arquivo de dados está vazio ou incompleto.");
    }

    controle = temporario;
    return CARGA_OK;
}

void Persistencia::salvar(const ControleGastos& controle) const {
    std::vector<Categoria> categorias = controle.categorias();
    std::map<std::string, int> codigos;

    for (std::vector<Categoria>::size_type i = 0; i < categorias.size(); ++i) {
        if (contemPontoEVirgula(categorias[i].nome())) {
            throw std::invalid_argument("O nome da categoria contém ';'.");
        }
        codigos[Gasto::normalizar(categorias[i].nome())] =
            static_cast<int>(i + 1);
    }

    std::vector<Gasto> gastos = controle.gastos();
    for (std::vector<Gasto>::size_type i = 0; i < gastos.size(); ++i) {
        if (contemPontoEVirgula(gastos[i].descricao())) {
            throw std::invalid_argument("A descrição do gasto contém ';'.");
        }
        if (codigos.find(Gasto::normalizar(gastos[i].categoria())) ==
            codigos.end()) {
            throw std::runtime_error("Um gasto referencia uma categoria inexistente.");
        }
    }

    std::string temporario = caminho_ + ".tmp";
    std::ofstream saida(temporario.c_str());
    if (!saida.is_open()) {
        throw std::runtime_error("Não foi possível criar o arquivo temporário.");
    }

    saida << CABECALHO << "\n";
    for (std::vector<Categoria>::size_type i = 0; i < categorias.size(); ++i) {
        saida << "C;" << (i + 1) << ";"
              << std::setprecision(17) << categorias[i].limite() << ";"
              << categorias[i].nome() << "\n";
    }

    for (std::vector<Gasto>::size_type i = 0; i < gastos.size(); ++i) {
        int codigo = codigos[Gasto::normalizar(gastos[i].categoria())];
        saida << "G;" << codigo << ";"
              << std::setprecision(17) << gastos[i].valor() << ";"
              << gastos[i].data().toString() << ";"
              << gastos[i].descricao() << "\n";
    }

    saida.close();
    if (saida.fail()) {
        std::remove(temporario.c_str());
        throw std::runtime_error("Falha ao escrever os dados no arquivo temporário.");
    }

    // No Linux, rename substitui o destino atomicamente. O original nunca é
    // removido antes da troca; se ela falhar, os dados anteriores permanecem.
    if (std::rename(temporario.c_str(), caminho_.c_str()) != 0) {
        std::remove(temporario.c_str());
        throw std::runtime_error("Não foi possível substituir o arquivo de dados.");
    }

}
