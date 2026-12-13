#include "analise.hpp"

#include "compressao.hpp"
#include "dados.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

namespace {

MetricasExecucao avaliarMetodo(const std::string& texto, int metodo) {
    MetricasExecucao res{};
    res.tamanhoOriginal = texto.size();

    auto t0 = std::chrono::steady_clock::now();
    std::string comprimido = comprime(texto, metodo);
    auto t1 = std::chrono::steady_clock::now();
    std::string descomprimido = descomprime(comprimido, metodo);
    auto t2 = std::chrono::steady_clock::now();

    res.tamanhoComprimido = comprimido.size();
    res.tempoCompMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    res.tempoDescMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    res.integro = (descomprimido == texto);

    // Se a compressao falhar (retorno vazio para entrada nao vazia), evita calcular 100% falso
    if (res.tamanhoOriginal > 0 && res.tamanhoComprimido > 0) {
        double orig = static_cast<double>(res.tamanhoOriginal);
        double comp = static_cast<double>(res.tamanhoComprimido);
        // Formula dos slides: (C(E) - C(S)) / C(E)
        res.taxaCompressao = ((orig - comp) / orig) * 100.0;
    } else {
        res.taxaCompressao = 0.0;
    }

    return res;
}

void imprimirBlocoMetodo(
    std::ostream& out,
    const std::string& nome,
    const std::vector<MetricasExecucao>& execucoes
) {
    double somaOrig = 0.0;
    double somaComp = 0.0;
    double somaTaxa = 0.0;
    double somaTempoComp = 0.0;
    double somaTempoDesc = 0.0;
    int totalIntegro = 0;

    out << "--- " << nome << " ---\n";
    out << std::left
        << std::setw(10) << "Execucao"
        << std::setw(14) << "Original(B)"
        << std::setw(16) << "Comprimido(B)"
        << std::setw(12) << "Taxa(%)"
        << std::setw(14) << "T.Comp(ms)"
        << std::setw(14) << "T.Desc(ms)"
        << "Integridade\n";

    out << std::fixed << std::setprecision(2);
    for (std::size_t i = 0; i < execucoes.size(); ++i) {
        const auto& e = execucoes[i];
        somaOrig += static_cast<double>(e.tamanhoOriginal);
        somaComp += static_cast<double>(e.tamanhoComprimido);
        somaTaxa += e.taxaCompressao;
        somaTempoComp += e.tempoCompMs;
        somaTempoDesc += e.tempoDescMs;
        if (e.integro) {
            totalIntegro++;
        }

        out << std::left
            << std::setw(10) << (i + 1)
            << std::setw(14) << e.tamanhoOriginal
            << std::setw(16) << e.tamanhoComprimido
            << std::setw(12) << e.taxaCompressao
            << std::setw(14) << e.tempoCompMs
            << std::setw(14) << e.tempoDescMs
            << (e.integro ? "OK" : "FALHOU") << "\n";
    }

    double qtd = static_cast<double>(execucoes.size());
    out << "Media (" << execucoes.size() << " execucoes): "
        << "Original = " << std::setprecision(0) << (somaOrig / qtd) << " B | "
        << "Comprimido = " << (somaComp / qtd) << " B | "
        << std::setprecision(2)
        << "Taxa media = " << (somaTaxa / qtd) << "% | "
        << "T.Comp medio = " << (somaTempoComp / qtd) << " ms | "
        << "T.Desc medio = " << (somaTempoDesc / qtd) << " ms | "
        << "Integridade = " << totalIntegro << "/" << execucoes.size() << "\n\n";
}

}  // namespace

bool executarAnalise(
    const std::string& diretorio,
    std::size_t n,
    int m,
    const std::string& caminhoSaida
) {
    if (n == 0) {
        std::cerr << "Erro: N deve ser maior que zero.\n";
        return false;
    }

    // O enunciado exige pelo menos M = 3 execucoes para o calculo das medias
    if (m < 3) {
        std::cout << "Aviso: ajustando M para o minimo exigido (3).\n";
        m = 3;
    }

    std::vector<MetricasExecucao> resultadosHuffman;
    std::vector<MetricasExecucao> resultadosLZW;
    resultadosHuffman.reserve(static_cast<std::size_t>(m));
    resultadosLZW.reserve(static_cast<std::size_t>(m));

    auto baseTempo = std::chrono::steady_clock::now().time_since_epoch().count();
    std::size_t qtdEfetiva = 0;

    for (int i = 0; i < m; ++i) {
        // Gera uma semente diferente por rodada para sortear amostras independentes
        unsigned int semente =
            static_cast<unsigned int>(baseTempo) + static_cast<unsigned int>(i + 1) * 1000003U;
        std::vector<RegistroMedQuAD> amostra =
            carregarRegistrosAleatorios(diretorio, n, semente);

        if (amostra.empty()) {
            std::cerr << "Erro: nao foi possivel recuperar registros para a analise.\n";
            return false;
        }

        qtdEfetiva = amostra.size();
        std::string texto = serializarRegistros(amostra);

        // Avalia Huffman e LZW sobre exatamente a mesma amostra em cada rodada
        resultadosHuffman.push_back(avaliarMetodo(texto, METODO_HUFFMAN));
        resultadosLZW.push_back(avaliarMetodo(texto, METODO_LZW));
    }

    std::ostringstream relatorio;
    relatorio << "=== Analise Comparativa de Compressao (MedQuAD) ===\n"
              << "Registros por execucao (N): " << qtdEfetiva << "\n"
              << "Numero de execucoes (M):    " << m << "\n\n";

    imprimirBlocoMetodo(relatorio, "Huffman (metodo 0)", resultadosHuffman);
    imprimirBlocoMetodo(relatorio, "LZW (metodo 1)", resultadosLZW);

    std::string textoFinal = relatorio.str();
    std::cout << "\n" << textoFinal;

    std::ofstream arq(caminhoSaida, std::ios::trunc);
    if (!arq.is_open()) {
        std::cerr << "Erro: nao foi possivel gravar " << caminhoSaida << "\n";
        return false;
    }
    arq << textoFinal;
    if (!arq.good()) {
        std::cerr << "Erro ao escrever em " << caminhoSaida << "\n";
        return false;
    }

    std::cout << "Resultados salvos em: " << caminhoSaida << "\n";
    return true;
}
