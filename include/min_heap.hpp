#ifndef MIN_HEAP_HPP
#define MIN_HEAP_HPP

#include <cstddef>
#include <utility>
#include <vector>

// Min-heap binaria em vetor para montar a arvore de Huffman
template <typename T, typename Comparador>
class MinHeap {
public:
    explicit MinHeap(Comparador comp = Comparador()) : comp_(comp) {}

    bool vazia() const { return dados_.empty(); }
    size_t tamanho() const { return dados_.size(); }

    void inserir(const T& valor) {
        dados_.push_back(valor);
        subir(dados_.size() - 1);
    }

    T removerMin() {
        T minimo = dados_[0];
        // Joga o ultimo elemento para a raiz e reajusta descendo
        dados_[0] = dados_.back();
        dados_.pop_back();
        if (!dados_.empty()) {
            descer(0);
        }
        return minimo;
    }

private:
    std::vector<T> dados_;
    Comparador comp_;
    // Sobe enquanto o no for menor que o pai
    void subir(size_t idx) {
        while (idx > 0) {
            size_t pai = (idx - 1) / 2;
            if (comp_(dados_[idx], dados_[pai])) {
                std::swap(dados_[idx], dados_[pai]);
                idx = pai;
            } else {
                break;
            }
        }
    }
    // Compara com os dois filhos para manter a propriedade de min-heap
    void descer(size_t idx) {
        size_t n = dados_.size();
        while (true) {
            size_t esq = 2 * idx + 1;
            size_t dir = 2 * idx + 2;
            size_t menor = idx;

            if (esq < n && comp_(dados_[esq], dados_[menor])) {
                menor = esq;
            }
            if (dir < n && comp_(dados_[dir], dados_[menor])) {
                menor = dir;
            }
            if (menor == idx) {
                break;
            }
            std::swap(dados_[idx], dados_[menor]);
            idx = menor;
        }
    }
};

#endif
