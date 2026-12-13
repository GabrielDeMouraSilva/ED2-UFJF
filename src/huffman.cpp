#include "huffman.hpp"

#include "bits.hpp"
#include "min_heap.hpp"

#include <cstdint>
#include <string>
#include <utility>

namespace {

struct NoHuffman {
    unsigned char simbolo;
    uint64_t frequencia;
    NoHuffman* esq;
    NoHuffman* dir;

    NoHuffman(unsigned char s, uint64_t f, NoHuffman* e = nullptr, NoHuffman* d = nullptr)
        : simbolo(s), frequencia(f), esq(e), dir(d) {}

    bool ehFolha() const { return esq == nullptr && dir == nullptr; }
};

struct ComparaNo {
    bool operator()(const NoHuffman* a, const NoHuffman* b) const {
        if (a->frequencia != b->frequencia) {
            return a->frequencia < b->frequencia;
        }
        return a->simbolo < b->simbolo;
    }
};

void destruirArvore(NoHuffman* no) {
    if (no == nullptr) {
        return;
    }
    destruirArvore(no->esq);
    destruirArvore(no->dir);
    delete no;
}

NoHuffman* construirArvore(const uint64_t freq[256]) {
    MinHeap<NoHuffman*, ComparaNo> heap;

    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            heap.inserir(new NoHuffman(static_cast<unsigned char>(i), freq[i]));
        }
    }

    if (heap.vazia()) {
        return nullptr;
    }

    // Une sempre as duas subarvores de menor frequencia ate sobrar apenas a raiz
    while (heap.tamanho() > 1) {
        NoHuffman* t1 = heap.removerMin();
        NoHuffman* t2 = heap.removerMin();
        // Usa o menor simbolo como desempate para manter a arvore deterministica
        unsigned char menorSimbolo = (t1->simbolo < t2->simbolo) ? t1->simbolo : t2->simbolo;
        NoHuffman* pai = new NoHuffman(menorSimbolo, t1->frequencia + t2->frequencia, t1, t2);
        heap.inserir(pai);
    }

    return heap.removerMin();
}

// Percorre a arvore gerando o codigo de cada folha: 0 para esquerda, 1 para direita
void gerarCodigos(const NoHuffman* no, std::string& caminho, std::string codigos[256]) {
    if (no == nullptr) {
        return;
    }
    if (no->ehFolha()) {
        codigos[no->simbolo] = caminho;
        return;
    }

    caminho.push_back('0');
    gerarCodigos(no->esq, caminho, codigos);
    caminho.pop_back();

    caminho.push_back('1');
    gerarCodigos(no->dir, caminho, codigos);
    caminho.pop_back();
}

// Serializa a arvore em pre-ordem: bit 1 + byte (folha) ou bit 0 (no interno)
void serializarArvore(const NoHuffman* no, EscritorBits& escritor) {
    if (no->ehFolha()) {
        escritor.escreverBit(1);
        escritor.escreverBits(static_cast<uint32_t>(no->simbolo), 8);
        return;
    }
    escritor.escreverBit(0);
    serializarArvore(no->esq, escritor);
    serializarArvore(no->dir, escritor);
}

NoHuffman* desserializarArvore(LeitorBits& leitor, int& nosCriados) {
    // Limite de seguranca: uma arvore binaria com ate 256 folhas tem no maximo 511 nos
    if (nosCriados >= 511) {
        return nullptr;
    }

    int tipo = 0;
    if (!leitor.lerBit(tipo)) {
        return nullptr;
    }

    nosCriados++;
    if (tipo == 1) {
        uint32_t simb = 0;
        if (!leitor.lerBits(8, simb)) {
            return nullptr;
        }
        return new NoHuffman(static_cast<unsigned char>(simb), 0);
    }

    NoHuffman* esq = desserializarArvore(leitor, nosCriados);
    if (esq == nullptr) {
        return nullptr;
    }
    NoHuffman* dir = desserializarArvore(leitor, nosCriados);
    if (dir == nullptr) {
        destruirArvore(esq);
        return nullptr;
    }
    return new NoHuffman(0, 0, esq, dir);
}

}  // namespace

std::string comprimirHuffman(const std::string& entrada) {
    if (entrada.empty()) {
        return "";
    }

    // Conta a ocorrencia de cada byte (0..255)
    uint64_t freq[256] = {0};
    for (char c : entrada) {
        freq[static_cast<unsigned char>(c)]++;
    }

    NoHuffman* raiz = construirArvore(freq);
    if (raiz == nullptr) {
        return "";
    }

    EscritorBits escritor;
    escritor.reservar(entrada.size() / 2 + 256);

    // Cabecalho: tamanho original em 32 bits seguido da arvore serializada
    escritor.escreverBits(static_cast<uint32_t>(entrada.size()), 32);
    serializarArvore(raiz, escritor);

    // Se so existe um simbolo distinto na entrada, o cabecalho ja basta para reconstruir tudo
    if (!raiz->ehFolha()) {
        std::string codigos[256];
        std::string caminho;
        gerarCodigos(raiz, caminho, codigos);

        for (char c : entrada) {
            const std::string& codigo = codigos[static_cast<unsigned char>(c)];
            for (char bit : codigo) {
                escritor.escreverBit(bit - '0');
            }
        }
    }

    escritor.finalizar();
    destruirArvore(raiz);
    return std::move(escritor.dados());
}

std::string descomprimirHuffman(const std::string& entrada) {
    if (entrada.empty()) {
        return "";
    }

    LeitorBits leitor(entrada);
    uint32_t tamanhoOriginal = 0;
    if (!leitor.lerBits(32, tamanhoOriginal) || tamanhoOriginal == 0) {
        return "";
    }

    int nosCriados = 0;
    NoHuffman* raiz = desserializarArvore(leitor, nosCriados);
    if (raiz == nullptr) {
        return "";
    }

    // Caso degenerado: entrada formada por repeticoes de um unico byte
    if (raiz->ehFolha()) {
        char simbolo = static_cast<char>(raiz->simbolo);
        destruirArvore(raiz);
        return std::string(tamanhoOriginal, simbolo);
    }

    std::string saida;
    saida.reserve(tamanhoOriginal);

    // Para exatamente em tamanhoOriginal para ignorar eventuais bits de padding no ultimo byte
    for (uint32_t i = 0; i < tamanhoOriginal; ++i) {
        const NoHuffman* atual = raiz;
        while (!atual->ehFolha()) {
            int bit = 0;
            if (!leitor.lerBit(bit)) {
                destruirArvore(raiz);
                return "";
            }
            atual = (bit == 0) ? atual->esq : atual->dir;
            if (atual == nullptr) {
                destruirArvore(raiz);
                return "";
            }
        }
        saida.push_back(static_cast<char>(atual->simbolo));
    }

    destruirArvore(raiz);
    return saida;
}
