#include "compressao.hpp"
#include "dados.hpp"

#include <cstddef>
#include <iostream>
#include <limits>
#include <string>

namespace {

// Descarta o restante da linha no buffer de entrada para evitar leituras sujas no menu
void limparEntrada() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// Le um inteiro validando falha de formato e fim de arquivo (EOF)
bool lerInteiro(int& valor) {
    if (!(std::cin >> valor)) {
        if (std::cin.eof()) {
            return false;
        }
        limparEntrada();
        return false;
    }
    limparEntrada();
    return true;
}

// Solicita e valida o codigo do algoritmo conforme o enunciado (0 = Huffman, 1 = LZW)
bool lerMetodo(int& metodo) {
    std::cout << "Escolha o metodo (0 = Huffman, 1 = LZW): ";
    if (!lerInteiro(metodo) || (metodo != METODO_HUFFMAN && metodo != METODO_LZW)) {
        std::cout << "Metodo invalido. Informe 0 (Huffman) ou 1 (LZW).\n";
        return false;
    }
    return true;
}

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

// Exibe o menu interativo com todas as operacoes exigidas para avaliacao
void exibirMenu(const std::string& diretorio, std::size_t n, std::uint64_t totalRegistros) {
    std::cout << "\n========================================\n"
              << "  DCC012 - Compressao de Dados (MedQuAD)\n"
              << "========================================\n"
              << "Diretorio: " << diretorio << "\n"
              << "Registros disponiveis: " << totalRegistros << " | N atual: " << n << "\n"
              << "----------------------------------------\n"
              << "1 - Comprimir/Descomprimir N registros (Huffman)\n"
              << "2 - Comprimir/Descomprimir N registros (LZW)\n"
              << "3 - Testar comprime/descomprime em string digitada\n"
              << "4 - Comprimir arquivo (medquad.txt/csv -> medquadComp.bin)\n"
              << "5 - Descomprimir arquivo (medquadComp.bin -> medquadDesc.txt)\n"
              << "6 - Executar analise comparativa (M >= 3 -> saida.txt)\n"
              << "7 - Alterar valor de N\n"
              << "0 - Sair\n"
              << "Escolha uma opcao: ";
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

    // Aceita N via linha de comando (Etapa 0) ou usa um valor padrao alteravel pelo menu
    if (argc >= 3) {
        if (!parseTamanhoPositivo(argv[2], n)) {
            std::cerr << "Erro: N invalido ('" << argv[2] << "'). Informe um inteiro positivo.\n";
            return 1;
        }
    } else {
        std::cout << "Aviso: N nao informado na linha de comando. Usando valor padrao N = "
                  << n << " (pode ser alterado no menu).\n";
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

    while (true) {
        exibirMenu(obterDiretorioDados(), n, totalRegistros);

        int opcao = -1;
        if (!lerInteiro(opcao)) {
            if (std::cin.eof()) {
                break;
            }
            std::cout << "Opcao invalida.\n";
            continue;
        }

        if (opcao == 0) {
            std::cout << "Encerrando programa.\n";
            break;
        }

        switch (opcao) {
            case 7: {
                std::cout << "Informe o novo valor de N (1 a " << totalRegistros << "): ";
                std::string entradaN;
                if (!std::getline(std::cin, entradaN)) {
                    break;
                }
                std::size_t novoN = 0;
                if (!parseTamanhoPositivo(entradaN, novoN)) {
                    std::cout << "Valor de N invalido.\n";
                    break;
                }
                if (novoN > totalRegistros) {
                    novoN = static_cast<std::size_t>(totalRegistros);
                    std::cout << "Ajustando N para o maximo disponivel (" << novoN << ").\n";
                }
                n = novoN;
                break;
            }
            default:
                std::cout << "Opcao ainda nao implementada ou invalida.\n";
                break;
        }
    }

    return 0;
}
