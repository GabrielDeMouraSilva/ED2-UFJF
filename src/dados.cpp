#include "dados.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

namespace {

const char* ARQ_DADOS_BIN = "medquad_dados.bin";
const char* ARQ_INDICE_BIN = "medquad_indice.bin";

std::string montarCaminhoNoDiretorio(const std::string& diretorio, const char* nomeArquivo) {
    if (diretorio.empty() || diretorio == ".") {
        return std::string(nomeArquivo);
    }
    char ultimo = diretorio.back();
    if (ultimo == '/' || ultimo == '\\') {
        return diretorio + nomeArquivo;
    }
    return diretorio + "/" + nomeArquivo;
}

bool arquivoExisteNaoVazio(const std::string& caminho) {
    std::ifstream arq(caminho, std::ios::binary | std::ios::ate);
    return arq.is_open() && arq.tellg() > 0;
}

void escreverStringBin(std::ofstream& out, const std::string& s) {
    std::uint32_t tam = static_cast<std::uint32_t>(s.size());
    out.write(reinterpret_cast<const char*>(&tam), sizeof(tam));
    if (tam > 0) {
        out.write(s.data(), tam);
    }
}

bool lerStringBin(std::ifstream& in, std::string& s) {
    std::uint32_t tam = 0;
    if (!in.read(reinterpret_cast<char*>(&tam), sizeof(tam))) {
        return false;
    }
    s.resize(tam);
    if (tam > 0 && !in.read(&s[0], tam)) {
        return false;
    }
    return true;
}

// Le uma linha logica de CSV respeitando aspas duplas (inclusive aspas escapadas "")
bool lerLinhaCSV(std::istream& in, std::vector<std::string>& campos) {
    campos.clear();
    std::string campoAtual;
    bool dentroAspas = false;
    bool leuAlgumCaractere = false;

    // Maquina de estados caractere a caractere: enquanto dentroAspas for true,
    // virgulas e quebras de linha fazem parte do campo; aspas duplas consecutivas ("") viram '"'
    char c;
    while (in.get(c)) {
        leuAlgumCaractere = true;

        if (dentroAspas) {
            if (c == '"') {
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
    return montarCaminhoNoDiretorio(diretorio, "medquad.csv");
}

bool garantirArquivosBinarios(const std::string& diretorio) {
    std::string caminhoDados = montarCaminhoNoDiretorio(diretorio, ARQ_DADOS_BIN);
    std::string caminhoIndice = montarCaminhoNoDiretorio(diretorio, ARQ_INDICE_BIN);

    if (arquivoExisteNaoVazio(caminhoDados) && arquivoExisteNaoVazio(caminhoIndice)) {
        return true;
    }

    std::string caminhoCsv = resolverCaminhoMedQuAD(diretorio);
    std::ifstream csv(caminhoCsv, std::ios::in | std::ios::binary);
    if (!csv.is_open()) {
        std::cerr << "Erro ao abrir o arquivo: " << caminhoCsv << "\n";
        return false;
    }

    std::ofstream binDados(caminhoDados, std::ios::binary | std::ios::trunc);
    std::ofstream binIndice(caminhoIndice, std::ios::binary | std::ios::trunc);
    if (!binDados.is_open() || !binIndice.is_open()) {
        std::cerr << "Erro ao criar arquivos binarios em: " << diretorio << "\n";
        return false;
    }

    // Reserva os 8 primeiros bytes do indice para gravar a contagem total no final
    std::uint64_t total = 0;
    binIndice.write(reinterpret_cast<const char*>(&total), sizeof(total));

    std::vector<std::string> campos;
    // Pula o cabecalho do CSV
    if (!lerLinhaCSV(csv, campos)) {
        return false;
    }

    while (lerLinhaCSV(csv, campos)) {
        if (campos.empty() || (campos.size() == 1 && campos[0].empty())) {
            continue;
        }
        campos.resize(4);

        // Grava o offset do registro no arquivo de dados para acesso direto depois
        std::uint64_t offset = static_cast<std::uint64_t>(binDados.tellp());
        binIndice.write(reinterpret_cast<const char*>(&offset), sizeof(offset));

        escreverStringBin(binDados, campos[0]);
        escreverStringBin(binDados, campos[1]);
        escreverStringBin(binDados, campos[2]);
        escreverStringBin(binDados, campos[3]);
        total++;
    }

    binIndice.seekp(0, std::ios::beg);
    binIndice.write(reinterpret_cast<const char*>(&total), sizeof(total));

    return binDados.good() && binIndice.good() && total > 0;
}

std::uint64_t obterTotalRegistrosBinario(const std::string& diretorio) {
    std::ifstream binIndice(montarCaminhoNoDiretorio(diretorio, ARQ_INDICE_BIN), std::ios::binary);
    if (!binIndice.is_open()) {
        return 0;
    }
    std::uint64_t total = 0;
    if (!binIndice.read(reinterpret_cast<char*>(&total), sizeof(total))) {
        return 0;
    }
    return total;
}

std::vector<RegistroMedQuAD> carregarRegistrosAleatorios(
    const std::string& diretorio,
    std::size_t n,
    unsigned int semente
) {
    std::vector<RegistroMedQuAD> resultado;
    if (n == 0) {
        return resultado;
    }

    std::ifstream binIndice(montarCaminhoNoDiretorio(diretorio, ARQ_INDICE_BIN), std::ios::binary);
    std::ifstream binDados(montarCaminhoNoDiretorio(diretorio, ARQ_DADOS_BIN), std::ios::binary);
    if (!binIndice.is_open() || !binDados.is_open()) {
        std::cerr << "Erro: arquivos binarios nao encontrados em " << diretorio << "\n";
        return resultado;
    }

    std::uint64_t total = 0;
    if (!binIndice.read(reinterpret_cast<char*>(&total), sizeof(total)) || total == 0) {
        return resultado;
    }

    std::uint64_t qtd = static_cast<std::uint64_t>(n);
    if (qtd > total) {
        qtd = total;
    }

    // Embaralhamento parcial de Fisher-Yates para sortear N indices sem repeticao
    std::vector<std::uint64_t> indices(total);
    for (std::uint64_t i = 0; i < total; ++i) {
        indices[i] = i;
    }

    std::mt19937 rng(semente);
    for (std::uint64_t i = 0; i < qtd; ++i) {
        std::uniform_int_distribution<std::uint64_t> dist(i, total - 1);
        std::swap(indices[i], indices[dist(rng)]);
    }

    resultado.reserve(qtd);
    for (std::uint64_t i = 0; i < qtd; ++i) {
        std::uint64_t posIndice = sizeof(std::uint64_t) + indices[i] * sizeof(std::uint64_t);
        binIndice.seekg(static_cast<std::streamoff>(posIndice), std::ios::beg);

        std::uint64_t offset = 0;
        if (!binIndice.read(reinterpret_cast<char*>(&offset), sizeof(offset))) {
            break;
        }

        binDados.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        RegistroMedQuAD reg;
        if (!lerStringBin(binDados, reg.pergunta) ||
            !lerStringBin(binDados, reg.resposta) ||
            !lerStringBin(binDados, reg.fonte) ||
            !lerStringBin(binDados, reg.foco)) {
            break;
        }
        resultado.push_back(std::move(reg));
    }

    return resultado;
}

std::vector<RegistroMedQuAD> carregarRegistrosMedQuAD(
    const std::string& caminhoArquivo,
    std::size_t maxRegistros
) {
    std::vector<RegistroMedQuAD> registros;
    std::ifstream arquivo(caminhoArquivo, std::ios::in | std::ios::binary);

    if (!arquivo.is_open()) {
        std::cerr << "Erro ao abrir o arquivo: " << caminhoArquivo << "\n";
        return registros;
    }

    std::vector<std::string> campos;
    if (!lerLinhaCSV(arquivo, campos)) {
        return registros;
    }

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
    std::ostringstream oss;
    for (const auto& r : registros) {
        oss << "Q: " << r.pergunta << "\n"
            << "A: " << r.resposta << "\n"
            << "S: " << r.fonte << "\n"
            << "F: " << r.foco << "\n---\n";
    }
    return oss.str();
}
