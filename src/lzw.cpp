#include "lzw.hpp"

#include "bits.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

// Limite de 12 bits fixa a tabela em ate 4096 entradas (0..4095) para caber em largura constante
constexpr int LARGURA_BITS = 12;
// 0..255 representam bytes literais; 256 limpa o dicionario; 257 inicia novas cadeias
constexpr uint32_t CODIGO_LIMPAR = 256;
constexpr uint32_t CODIGO_INICIAL = 257;
constexpr uint32_t CODIGO_MAXIMO = (1U << LARGURA_BITS) - 1;  // 4095

// Reinicia a tabela de compressao com todos os simbolos de 1 byte (0..255)
void inicializarDicionarioCompressao(std::unordered_map<std::string, uint32_t>& dict, uint32_t& proximoCodigo) {
    dict.clear();
    dict.reserve(4096);
    for (uint32_t i = 0; i < 256; ++i) {
        dict.emplace(std::string(1, static_cast<char>(i)), i);
    }
    proximoCodigo = CODIGO_INICIAL;
}

// Espelha a inicializacao na descompressao usando indice direto no vetor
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

    // Cabecalho de 32 bits com o tamanho original para cortar eventual preenchimento do ultimo byte
    escritor.escreverBits(static_cast<uint32_t>(entrada.size()), 32);

    std::unordered_map<std::string, uint32_t> dicionario;
    uint32_t proximoCodigo = CODIGO_INICIAL;
    inicializarDicionarioCompressao(dicionario, proximoCodigo);

    // 'atual' guarda a maior cadeia conhecida que casa com a entrada ate o momento
    std::string atual(1, entrada[0]);

    for (size_t i = 1; i < entrada.size(); ++i) {
        char c = entrada[i];
        std::string candidato = atual;
        candidato.push_back(c);

        // Enquanto atual + c existir no dicionario, estende a cadeia sem emitir codigo ainda
        if (dicionario.find(candidato) != dicionario.end()) {
            atual = std::move(candidato);
        } else {
            escritor.escreverBits(dicionario.at(atual), LARGURA_BITS);

            if (proximoCodigo <= CODIGO_MAXIMO) {
                dicionario.emplace(std::move(candidato), proximoCodigo++);
            } else {
                // Ao esgotar os codigos de 12 bits, emite CODIGO_LIMPAR para sincronizar o decodificador
                escritor.escreverBits(CODIGO_LIMPAR, LARGURA_BITS);
                inicializarDicionarioCompressao(dicionario, proximoCodigo);
                // Registra o par de transicao apos o reset para acompanhar o fluxo do decodificador
                if (proximoCodigo <= CODIGO_MAXIMO) {
                    std::string novoPar(1, atual.back());
                    novoPar.push_back(c);
                    dicionario.emplace(std::move(novoPar), proximoCodigo++);
                }
            }

            atual.assign(1, c);
        }
    }

    // Emite o codigo correspondente a ultima cadeia pendente e alinha o byte final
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
    // Se o fluxo comecar com limpeza, avanca para o primeiro codigo de dado real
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
    // Interrompe assim que atinge tamanhoOriginal para ignorar bits de padding no fim
    while (saida.size() < tamanhoOriginal && leitor.lerBits(LARGURA_BITS, codigoAtual)) {
        if (codigoAtual == CODIGO_LIMPAR) {
            inicializarDicionarioDescompressao(dicionario, proximoCodigo);
            if (saida.size() >= tamanhoOriginal) {
                break;
            }
            // Apos limpar a tabela, o proximo codigo lido passa a ser a nova referencia anterior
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
            // Caso KwKwK: o codificador emitiu o codigo antes de envia-lo, entao comeca com cadeiaAnterior[0]
            entradaAtual = cadeiaAnterior + cadeiaAnterior[0];
        } else {
            return "";
        }

        for (char ch : entradaAtual) {
            if (saida.size() < tamanhoOriginal) {
                saida.push_back(ch);
            }
        }

        // Cada novo codigo lido permite reconstruir a entrada criada logo apos o codigo anterior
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