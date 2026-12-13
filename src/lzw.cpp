#include "lzw.hpp"

#include "bits.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr int LARGURA_BITS = 12;
constexpr uint32_t CODIGO_LIMPAR = 256;
constexpr uint32_t CODIGO_INICIAL = 257;
constexpr uint32_t CODIGO_MAXIMO = (1U << LARGURA_BITS) - 1;  // 4095

void inicializarDicionarioCompressao(std::unordered_map<std::string, uint32_t>& dict, uint32_t& proximoCodigo) {
    dict.clear();
    dict.reserve(4096);
    for (uint32_t i = 0; i < 256; ++i) {
        dict.emplace(std::string(1, static_cast<char>(i)), i);
    }
    proximoCodigo = CODIGO_INICIAL;
}

void inicializarDicionarioDescompressao(std::vector<std::string>& dict, uint32_t& proximoCodigo) {
    dict.clear();
    dict.reserve(4096);
    for (uint32_t i = 0; i < 256; ++i) {
        dict.push_back(std::string(1, static_cast<char>(i)));
    }
    proximoCodigo = CODIGO_INICIAL;
}

}  // namespace

std::string comprimirLZW(const std::string& entrada) {
    if (entrada.empty()) {
        return "";
    }

    EscritorBits escritor;
    escritor.reservar(entrada.size() / 2 + 64);

    // Grava o tamanho original em bytes para delimitar a leitura na descompressao
    escritor.escreverBits(static_cast<uint32_t>(entrada.size()), 32);

    std::unordered_map<std::string, uint32_t> dicionario;
    uint32_t proximoCodigo = CODIGO_INICIAL;
    inicializarDicionarioCompressao(dicionario, proximoCodigo);

    std::string atual(1, entrada[0]);

    for (size_t i = 1; i < entrada.size(); ++i) {
        char c = entrada[i];
        std::string candidato = atual;
        candidato.push_back(c);

        if (dicionario.find(candidato) != dicionario.end()) {
            atual = std::move(candidato);
        } else {
            escritor.escreverBits(dicionario.at(atual), LARGURA_BITS);

            if (proximoCodigo <= CODIGO_MAXIMO) {
                dicionario.emplace(std::move(candidato), proximoCodigo++);
            } else {
                // Dicionario cheio: emite codigo de limpeza e reinicia a tabela
                escritor.escreverBits(CODIGO_LIMPAR, LARGURA_BITS);
                inicializarDicionarioCompressao(dicionario, proximoCodigo);
                if (proximoCodigo <= CODIGO_MAXIMO) {
                    std::string novoPar(1, atual.back());
                    novoPar.push_back(c);
                    dicionario.emplace(std::move(novoPar), proximoCodigo++);
                }
            }

            atual.assign(1, c);
        }
    }

    escritor.escreverBits(dicionario.at(atual), LARGURA_BITS);
    escritor.finalizar();

    return std::move(escritor.dados());
}

std::string descomprimirLZW(const std::string& entrada) {
    if (entrada.empty()) {
        return "";
    }

    LeitorBits leitor(entrada);
    uint32_t tamanhoOriginal = 0;
    if (!leitor.lerBits(32, tamanhoOriginal) || tamanhoOriginal == 0) {
        return "";
    }

    std::vector<std::string> dicionario;
    uint32_t proximoCodigo = CODIGO_INICIAL;
    inicializarDicionarioDescompressao(dicionario, proximoCodigo);

    uint32_t codigoAnterior = 0;
    if (!leitor.lerBits(LARGURA_BITS, codigoAnterior)) {
        return "";
    }
    if (codigoAnterior == CODIGO_LIMPAR) {
        if (!leitor.lerBits(LARGURA_BITS, codigoAnterior)) {
            return "";
        }
    }
    if (codigoAnterior >= dicionario.size()) {
        return "";
    }

    std::string saida;
    saida.reserve(tamanhoOriginal);

    std::string cadeiaAnterior = dicionario[codigoAnterior];
    for (char ch : cadeiaAnterior) {
        if (saida.size() < tamanhoOriginal) {
            saida.push_back(ch);
        }
    }

    uint32_t codigoAtual = 0;
    while (saida.size() < tamanhoOriginal && leitor.lerBits(LARGURA_BITS, codigoAtual)) {
        if (codigoAtual == CODIGO_LIMPAR) {
            inicializarDicionarioDescompressao(dicionario, proximoCodigo);
            if (saida.size() >= tamanhoOriginal) {
                break;
            }
            if (!leitor.lerBits(LARGURA_BITS, codigoAnterior)) {
                break;
            }
            if (codigoAnterior >= dicionario.size()) {
                return "";
            }
            cadeiaAnterior = dicionario[codigoAnterior];
            for (char ch : cadeiaAnterior) {
                if (saida.size() < tamanhoOriginal) {
                    saida.push_back(ch);
                }
            }
            continue;
        }

        std::string entradaAtual;
        if (codigoAtual < dicionario.size()) {
            entradaAtual = dicionario[codigoAtual];
        } else if (codigoAtual == proximoCodigo) {
            // Caso especial do LZW: codigo ainda nao inserido equivale a anterior + anterior[0]
            entradaAtual = cadeiaAnterior + cadeiaAnterior[0];
        } else {
            return "";
        }

        for (char ch : entradaAtual) {
            if (saida.size() < tamanhoOriginal) {
                saida.push_back(ch);
            }
        }

        if (proximoCodigo <= CODIGO_MAXIMO) {
            std::string novaEntrada = cadeiaAnterior + entradaAtual[0];
            dicionario.push_back(std::move(novaEntrada));
            ++proximoCodigo;
        }

        cadeiaAnterior = std::move(entradaAtual);
    }

    if (saida.size() != tamanhoOriginal) {
        return "";
    }

    return saida;
}
