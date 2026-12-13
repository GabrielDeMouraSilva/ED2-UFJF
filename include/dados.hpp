#ifndef DADOS_HPP
#define DADOS_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct RegistroMedQuAD {
    std::string pergunta;
    std::string resposta;
    std::string fonte;
    std::string foco;
};

// Monta o caminho completo para medquad.csv a partir do diretorio informado
std::string resolverCaminhoMedQuAD(const std::string& diretorio);

// Verifica se os arquivos binarios (dados + indice) existem no diretorio;
// se nao existirem, le o medquad.csv e gera os binarios (Etapa 0)
bool garantirArquivosBinarios(const std::string& diretorio);

// Retorna o total de registros gravados no arquivo binario de indice
std::uint64_t obterTotalRegistrosBinario(const std::string& diretorio);

// Recupera N registros aleatorios distintos diretamente dos arquivos binarios
std::vector<RegistroMedQuAD> carregarRegistrosAleatorios(
    const std::string& diretorio,
    std::size_t n,
    unsigned int semente
);

// Le ate maxRegistros registros direto do CSV (se maxRegistros == 0, le todos)
std::vector<RegistroMedQuAD> carregarRegistrosMedQuAD(
    const std::string& caminhoArquivo,
    std::size_t maxRegistros = 0
);

// Serializa os registros carregados em um unico bloco de texto para compressao
std::string serializarRegistros(const std::vector<RegistroMedQuAD>& registros);

#endif // DADOS_HPP
