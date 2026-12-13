#include "dados.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

// Lê uma linha lógica de CSV respeitando aspas duplas (inclusive aspas escapadas "")
bool lerLinhaCSV(std::istream& in, std::vector<std::string>& campos) {
    campos.clear();
    std::string campoAtual;
    bool dentroAspas = false;
    bool leuAlgumCaractere = false;

    // Máquina de estados caractere a caractere: enquanto dentroAspas for true,
    // vírgulas e quebras de linha fazem parte do campo; aspas duplas consecutivas ("") viram um '"'
    char c;
    char c;
    while (in.get(c)) {
        leuAlgumCaractere = true;

        if (dentroAspas) {
            if (c == '"') {
                // Verifica se é "" (aspas escapada)
                if (in.peek() == '"') {
                    char proximo;
                    in.get(proximo);
                    campoAtual.push_back('"');
                } else {
                    dentroAspas = false;
                }
            } else {
                campoAtual.push_back(c);
            }
        } else {
            if (c == '"') {
                dentroAspas = true;
            } else if (c == ',') {
                campos.push_back(campoAtual);
                campoAtual.clear();
            } else if (c == '\r') {
                // Ignora \r antes de \n
                if (in.peek() == '\n') {
                    char proximo;
                    in.get(proximo);
                }
                campos.push_back(campoAtual);
                return true;
            } else if (c == '\n') {
                campos.push_back(campoAtual);
                return true;
            } else {
                campoAtual.push_back(c);
            }
        }
    }

    if (leuAlgumCaractere) {
        campos.push_back(campoAtual);
        return true;
    }

    return false;
}

} // namespace

std::string resolverCaminhoMedQuAD(const std::string& diretorio) {
    if (diretorio.empty()) {
        return "medquad.csv";
    }
    char ultimo = diretorio.back();
    if (ultimo == '/' || ultimo == '\\') {
        return diretorio + "medquad.csv";
    }
    return diretorio + "/medquad.csv";
}

std::vector<RegistroMedQuAD> carregarRegistrosMedQuAD(
    const std::string& caminhoArquivo,
    std::size_t maxRegistros
) {
    std::vector<RegistroMedQuAD> registros;
    // Abre em modo binário para ler \r e \n explicitamente sem conversão do stream
    std::ifstream arquivo(caminhoArquivo, std::ios::in | std::ios::binary);

    if (!arquivo.is_open()) {
        std::cerr << "Erro ao abrir o arquivo: " << caminhoArquivo << "\n";
        return registros;
    }

    std::vector<std::string> campos;
    // Lê o cabeçalho (primeira linha), se existir
    if (!lerLinhaCSV(arquivo, campos)) {
        return registros;
    }

    // Interrompe ao atingir maxRegistros (quando > 0) e ignora linhas sem campos
    while (lerLinhaCSV(arquivo, campos)) {
        if (maxRegistros > 0 && registros.size() >= maxRegistros) {
            break;
        }
        if (campos.empty()) {
            continue;
        }

        RegistroMedQuAD reg;
        if (campos.size() >= 1) reg.pergunta = campos[0];
        if (campos.size() >= 2) reg.resposta = campos[1];
        if (campos.size() >= 3) reg.fonte = campos[2];
        if (campos.size() >= 4) reg.foco = campos[3];

        registros.push_back(std::move(reg));
    }

    return registros;
}

std::string serializarRegistros(const std::vector<RegistroMedQuAD>& registros) {
    // Concatena os registros em um único buffer textual delimitado por "---"
    std::ostringstream oss;
    for (const auto& r : registros) {
        oss << "Q: " << r.pergunta << "\n"
            << "A: " << r.resposta << "\n"
            << "S: " << r.fonte << "\n"
            << "F: " << r.foco << "\n---\n";
    }
    return oss.str();
}
