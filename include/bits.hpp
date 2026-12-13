#ifndef BITS_HPP
#define BITS_HPP

#include <cstddef>
#include <cstdint>
#include <string>

// Empacota bits (MSB primeiro) dentro de uma string binaria para evitar gastar 1 byte por bit
class EscritorBits {
public:
    EscritorBits() : byteAtual_(0), bitsNoByte_(0) {}

    void reservar(size_t bytes) { buffer_.reserve(bytes); }

    void escreverBit(int bit) {
        // Desloca para a esquerda e encaixa o novo bit no final; ao fechar 8 bits, grava o byte
        byteAtual_ = static_cast<unsigned char>((byteAtual_ << 1) | (bit & 1));
        bitsNoByte_++;
        if (bitsNoByte_ == 8) {
            buffer_.push_back(static_cast<char>(byteAtual_));
            byteAtual_ = 0;
            bitsNoByte_ = 0;
        }
    }

    void escreverBits(uint32_t valor, int qtdBits) {
        // Envia do bit mais significativo para o menos significativo
        for (int i = qtdBits - 1; i >= 0; --i) {
            escreverBit(static_cast<int>((valor >> i) & 1U));
        }
    }

    // Se sobrar um byte incompleto no final, preenche os bits restantes com zero a direita
    void finalizar() {
        if (bitsNoByte_ > 0) {
            byteAtual_ = static_cast<unsigned char>(byteAtual_ << (8 - bitsNoByte_));
            buffer_.push_back(static_cast<char>(byteAtual_));
            byteAtual_ = 0;
            bitsNoByte_ = 0;
        }
    }

    const std::string& dados() const { return buffer_; }
    std::string& dados() { return buffer_; }

private:
    std::string buffer_;
    unsigned char byteAtual_;
    int bitsNoByte_;
};

// Le bits na mesma ordem (MSB primeiro) a partir de uma string binaria
class LeitorBits {
public:
    LeitorBits(const std::string& dados, size_t offsetBytes = 0)
        : dados_(dados), posByte_(offsetBytes), posBit_(0) {}

    bool lerBit(int& bit) {
        if (posByte_ >= dados_.size()) {
            return false;
        }
        unsigned char atual = static_cast<unsigned char>(dados_[posByte_]);
        // Extrai o bit da esquerda para a direita usando posBit_ como deslocamento
        bit = (atual >> (7 - posBit_)) & 1;
        posBit_++;
        if (posBit_ == 8) {
            posBit_ = 0;
            posByte_++;
        }
        return true;
    }

    bool lerBits(int qtdBits, uint32_t& valor) {
        valor = 0;
        for (int i = 0; i < qtdBits; ++i) {
            int b = 0;
            if (!lerBit(b)) {
                return false;
            }
            valor = (valor << 1) | static_cast<uint32_t>(b);
        }
        return true;
    }

private:
    const std::string& dados_;
    size_t posByte_;
    int posBit_;
};

#endif
