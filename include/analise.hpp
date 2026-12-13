#ifndef ANALISE_HPP
#define ANALISE_HPP

#include <cstddef>
#include <string>

struct MetricasExecucao {
    std::size_t tamanhoOriginal;
    std::size_t tamanhoComprimido;
    double taxaCompressao;
    double tempoCompMs;
    double tempoDescMs;
    bool integro;
};

// Executa M >= 3 rodadas aleatorias com N registros para Huffman e LZW,
// calcula as medias e grava os resultados individuais e medios em caminhoSaida.
bool executarAnalise(
    const std::string& diretorio,
    std::size_t n,
    int m,
    const std::string& caminhoSaida
);

#endif // ANALISE_HPP
