#include "compressao.hpp"

#include "huffman.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace {

std::string g_diretorioDados = ".";

std::string montarCaminho(const std::string& nomeArquivo) {
    if (g_diretorioDados.empty() || g_diretorioDados == ".") {
        return nomeArquivo;
    }
    return g_diretorioDados + "/" + nomeArquivo;
}

bool lerArquivoCompleto(const std::string& caminho, std::string& conteudo) {
    std::ifstream arq(caminho, std::ios::binary | std::ios::ate);
    if (!arq.is_open()) {
        return false;
    }

    std::streamsize tam = arq.tellg();
    if (tam < 0) {
        return false;
    }

    conteudo.resize(static_cast<size_t>(tam));
    arq.seekg(0, std::ios::beg);
    if (tam > 0 && !arq.read(&conteudo[0], tam)) {
        return false;
    }
    return true;
}

bool gravarArquivoCompleto(const std::string& caminho, const std::string& conteudo) {
    std::ofstream arq(caminho, std::ios::binary | std::ios::trunc);
    if (!arq.is_open()) {
        return false;
    }
    if (!conteudo.empty()) {
        arq.write(conteudo.data(), static_cast<std::streamsize>(conteudo.size()));
    }
    return arq.good();
}

}  // namespace

void definirDiretorioDados(const std::string& diretorio) {
    if (diretorio.empty()) {
        g_diretorioDados = ".";
        return;
    }

    g_diretorioDados = diretorio;
    // Remove barra final sobrando para padronizar a concatenacao com o nome do arquivo
    while (g_diretorioDados.size() > 1 &&
           (g_diretorioDados.back() == '/' || g_diretorioDados.back() == '\\')) {
        g_diretorioDados.pop_back();
    }
}

std::string obterDiretorioDados() {
    return g_diretorioDados;
}

std::string comprime(std::string str, int metodo) {
    if (metodo == METODO_HUFFMAN) {
        return comprimirHuffman(str);
    }
    if (metodo == METODO_LZW) {
        // TODO: ligar comprimirLZW(str) quando lzw.hpp/lzw.cpp forem implementados
        std::cerr << "Metodo LZW ainda nao implementado.\n";
        return "";
    }
    std::cerr << "Metodo invalido: " << metodo << "\n";
    return "";
}

std::string descomprime(std::string str, int metodo) {
    if (metodo == METODO_HUFFMAN) {
        return descomprimirHuffman(str);
    }
    if (metodo == METODO_LZW) {
        // TODO: ligar descomprimirLZW(str) quando lzw.hpp/lzw.cpp forem implementados
        std::cerr << "Metodo LZW ainda nao implementado.\n";
        return "";
    }
    std::cerr << "Metodo invalido: " << metodo << "\n";
    return "";
}

void comprime(int metodo) {
    if (metodo != METODO_HUFFMAN && metodo != METODO_LZW) {
        std::cerr << "Metodo invalido: " << metodo << "\n";
        return;
    }

    // Procura primeiro medquad.txt e, se nao existir, usa medquad.csv conforme o enunciado
    std::string caminhoEntrada = montarCaminho("medquad.txt");
    std::string conteudo;
    if (!lerArquivoCompleto(caminhoEntrada, conteudo)) {
        caminhoEntrada = montarCaminho("medquad.csv");
        if (!lerArquivoCompleto(caminhoEntrada, conteudo)) {
            std::cerr << "Erro: nao foi possivel abrir medquad.txt nem medquad.csv em '"
                      << g_diretorioDados << "'.\n";
            return;
        }
    }

    auto t0 = std::chrono::steady_clock::now();
    std::string comprimido = comprime(conteudo, metodo);
    auto t1 = std::chrono::steady_clock::now();

    if (!conteudo.empty() && comprimido.empty()) {
        return;
    }

    std::string caminhoSaida = montarCaminho("medquadComp.bin");
    if (!gravarArquivoCompleto(caminhoSaida, comprimido)) {
        std::cerr << "Erro ao gravar " << caminhoSaida << "\n";
        return;
    }

    double tempoMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double taxa = conteudo.empty() ? 0.0
        : (static_cast<double>(conteudo.size()) - static_cast<double>(comprimido.size())) /
              static_cast<double>(conteudo.size()) * 100.0;

    std::cout << std::fixed << std::setprecision(2)
              << "Arquivo comprimido (" << (metodo == METODO_HUFFMAN ? "Huffman" : "LZW") << "):\n"
              << "  Entrada: " << caminhoEntrada << " (" << conteudo.size() << " bytes)\n"
              << "  Saida:   " << caminhoSaida << " (" << comprimido.size() << " bytes)\n"
              << "  Taxa de compressao: " << taxa << "% | Tempo: " << tempoMs << " ms\n";
}

void descomprime(int metodo) {
    if (metodo != METODO_HUFFMAN && metodo != METODO_LZW) {
        std::cerr << "Metodo invalido: " << metodo << "\n";
        return;
    }

    std::string caminhoEntrada = montarCaminho("medquadComp.bin");
    std::string comprimido;
    if (!lerArquivoCompleto(caminhoEntrada, comprimido)) {
        std::cerr << "Erro: nao foi possivel abrir " << caminhoEntrada << "\n";
        return;
    }

    auto t0 = std::chrono::steady_clock::now();
    std::string descomprimido = descomprime(comprimido, metodo);
    auto t1 = std::chrono::steady_clock::now();

    if (!comprimido.empty() && descomprimido.empty()) {
        std::cerr << "Erro ao descomprimir " << caminhoEntrada << ".\n";
        return;
    }

    std::string caminhoSaida = montarCaminho("medquadDesc.txt");
    if (!gravarArquivoCompleto(caminhoSaida, descomprimido)) {
        std::cerr << "Erro ao gravar " << caminhoSaida << "\n";
        return;
    }

    double tempoMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << std::fixed << std::setprecision(2)
              << "Arquivo descomprimido (" << (metodo == METODO_HUFFMAN ? "Huffman" : "LZW") << "):\n"
              << "  Entrada: " << caminhoEntrada << " (" << comprimido.size() << " bytes)\n"
              << "  Saida:   " << caminhoSaida << " (" << descomprimido.size() << " bytes)\n"
              << "  Tempo: " << tempoMs << " ms\n";
}
