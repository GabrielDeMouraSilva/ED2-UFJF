#include "analise.hpp"
#include "compressao.hpp"
#include "dados.hpp"

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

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

// Sorteia N registros dos arquivos binarios, serializa e testa compressao/descompressao em memoria
void testarAmostraEmMemoria(const std::string& diretorio, std::size_t n, int metodo) {
    unsigned int semente = static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()
    );

    std::vector<RegistroMedQuAD> amostra = carregarRegistrosAleatorios(diretorio, n, semente);
    if (amostra.empty()) {
        std::cerr << "Erro: nao foi possivel carregar registros aleatorios.\n";
        return;
    }

    std::string texto = serializarRegistros(amostra);

    auto t0 = std::chrono::steady_clock::now();
    std::string comprimido = comprime(texto, metodo);
    auto t1 = std::chrono::steady_clock::now();
    std::string descomprimido = descomprime(comprimido, metodo);
    auto t2 = std::chrono::steady_clock::now();

    double tempoCompMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double tempoDescMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    bool integro = (descomprimido == texto);

    // Evita calcular taxa falsa de 100% caso a compressao falhe e devolva string vazia
    double taxa = 0.0;
    if (!texto.empty() && !comprimido.empty()) {
        double orig = static_cast<double>(texto.size());
        double comp = static_cast<double>(comprimido.size());
        taxa = ((orig - comp) / orig) * 100.0;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "\nResultado (" << (metodo == METODO_HUFFMAN ? "Huffman" : "LZW")
              << ", N = " << amostra.size() << "):\n"
              << "  Tamanho original:   " << texto.size() << " bytes\n"
              << "  Tamanho comprimido: " << comprimido.size() << " bytes\n"
              << "  Taxa de compressao: " << taxa << "%\n"
              << "  Tempo compressao:   " << tempoCompMs << " ms\n"
              << "  Tempo descompressao:" << tempoDescMs << " ms\n"
              << "  Integridade:        " << (integro ? "OK" : "FALHOU") << "\n";
}

// Permite testar diretamente as funcoes comprime(string, metodo) e descomprime(string, metodo)
void testarStringDigitada() {
    int metodo = METODO_HUFFMAN;
    if (!lerMetodo(metodo)) {
        return;
    }

    std::cout << "Digite a string a ser comprimida: ";
    std::string texto;
    if (!std::getline(std::cin, texto)) {
        return;
    }

    std::string comprimido = comprime(texto, metodo);
    std::string descomprimido = descomprime(comprimido, metodo);
    bool integro = (descomprimido == texto);

    double taxa = 0.0;
    if (!texto.empty() && !comprimido.empty()) {
        double orig = static_cast<double>(texto.size());
        double comp = static_cast<double>(comprimido.size());
        taxa = ((orig - comp) / orig) * 100.0;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "\nResultado (" << (metodo == METODO_HUFFMAN ? "Huffman" : "LZW") << "):\n"
              << "  Original:    " << texto.size() << " bytes\n"
              << "  Comprimido:  " << comprimido.size() << " bytes\n"
              << "  Taxa:        " << taxa << "%\n"
              << "  Integridade: " << (integro ? "OK" : "FALHOU") << "\n";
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
            case 1:
                testarAmostraEmMemoria(obterDiretorioDados(), n, METODO_HUFFMAN);
                break;
            case 2:
                testarAmostraEmMemoria(obterDiretorioDados(), n, METODO_LZW);
                break;
            case 3:
                testarStringDigitada();
                break;
            case 4: {
                int metodo = METODO_HUFFMAN;
                if (lerMetodo(metodo)) {
                    comprime(metodo);
                }
                break;
            }
            case 5: {
                int metodo = METODO_HUFFMAN;
                if (lerMetodo(metodo)) {
                    descomprime(metodo);
                }
                break;
            }
            case 6: {
                int m = 3;
                std::cout << "Informe o numero de execucoes M (minimo 3): ";
                if (!lerInteiro(m)) {
                    std::cout << "Valor invalido.\n";
                    break;
                }
                // Salva resultados individuais e medias em saida.txt no diretorio atual
                executarAnalise(obterDiretorioDados(), n, m, "saida.txt");
                break;
            }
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
                std::cout << "Opcao invalida.\n";
                break;
        }
    }

    return 0;
}
