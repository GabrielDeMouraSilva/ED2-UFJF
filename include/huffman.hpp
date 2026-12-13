#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <string>

// Comprime uma string qualquer usando Huffman (grava a arvore no cabecalho)
std::string comprimirHuffman(const std::string& entrada);

// Descomprime uma string gerada por comprimirHuffman
std::string descomprimirHuffman(const std::string& entrada);

#endif // HUFFMAN_HPP
