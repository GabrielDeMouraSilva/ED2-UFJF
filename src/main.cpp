#include "compressao.hpp"
#include "dados.hpp"

#include <cstddef>
#include <iostream>
#include <string>

namespace {

// Converte texto para inteiro positivo garantindo que nao haja caracteres extras nem sinal negativo
bool parseTamanhoPositivo(const std::string& texto, std::size_t& saida) {
    if (texto.empty() || texto[0] == '-') {
        return false;
    }
    try {
        std::size_t pos = 0;
        unsigned long long val = std::stoull(texto, &pos);
        if (pos != texto.size() || val == 0) {
            return false;
        }
        saida = static_cast<std::size_t>(val);
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <diretorio_dados> [N]\n"
                  << "Exemplo: " << argv[0] << " /diretorio/contendo/arquivos/ 1000\n";
        return 1;
    }

    std::string diretorio = argv[1];
    std::size_t n = 1000;

    // Aceita N via linha de comando (Etapa 0) ou usa um valor padrao alteravel depois
    if (argc >= 3) {
        if (!parseTamanhoPositivo(argv[2], n)) {
            std::cerr << "Erro: N invalido ('" << argv[2] << "'). Informe um inteiro positivo.\n";
            return 1;
        }
    } else {
        std::cout << "Aviso: N nao informado na linha de comando. Usando valor padrao N = "
                  << n << ".\n";
    }

    // Configura o diretorio base usado por comprime(metodo) e descomprime(metodo)
    definirDiretorioDados(diretorio);

    // Etapa 0: verifica se os arquivos binarios ja existem; caso contrario, gera a partir do CSV
    std::cout << "Verificando arquivos binarios em '" << obterDiretorioDados() << "'...\n";
    if (!garantirArquivosBinarios(obterDiretorioDados())) {
        std::cerr << "Erro: nao foi possivel preparar os arquivos binarios em '"
                  << obterDiretorioDados() << "'.\n";
        return 1;
    }

    std::uint64_t totalRegistros = obterTotalRegistrosBinario(obterDiretorioDados());
    if (totalRegistros == 0) {
        std::cerr << "Erro: nenhum registro encontrado nos arquivos binarios.\n";
        return 1;
    }

    // Garante que N nao ultrapasse o total de registros disponiveis no dataset
    if (n > totalRegistros) {
        std::cout << "Aviso: N (" << n << ") maior que o total disponivel (" << totalRegistros
                  << "). Ajustando N para " << totalRegistros << ".\n";
        n = static_cast<std::size_t>(totalRegistros);
    }

    std::cout << "Arquivos prontos. Registros disponiveis: " << totalRegistros
              << " | N = " << n << "\n";
    return 0;
}
