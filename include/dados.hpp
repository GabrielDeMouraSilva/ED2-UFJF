#ifndef DADOS_HPP
#define DADOS_HPP

#include <cstddef>
#include <string>
#include <vector>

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

// Serializa os registros carregados em um único bloco de texto para compressão
std::string serializarRegistros(const std::vector<RegistroMedQuAD>& registros);

#endif // DADOS_HPP