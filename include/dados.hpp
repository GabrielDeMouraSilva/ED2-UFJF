#ifndef DADOS_HPP
#define DADOS_HPP

#include <cstddef>
#include <string>
#include <vector>

// Representa um registro do dataset MedQuAD mapeado das 4 primeiras colunas do CSV
struct RegistroMedQuAD {
    std::string pergunta;
    std::string resposta;
    std::string fonte;
    std::string foco;
};

// Monta o caminho completo para medquad.csv a partir do diretório informado
std::string resolverCaminhoMedQuAD(const std::string& diretorio);

// Lê até maxRegistros registros do CSV (se maxRegistros == 0, lê todos)
std::vector<RegistroMedQuAD> carregarRegistrosMedQuAD(
    const std::string& caminhoArquivo,
    std::size_t maxRegistros = 0
);

// Serializa os registros em texto plano com marcadores (Q:, A:, S:, F: e ---)
// para alimentar os algoritmos de compressão; revise se a descompressão exigirá outro formato
std::string serializarRegistros(const std::vector<RegistroMedQuAD>& registros);

#endif // DADOS_HPP