#ifndef LZW_HPP
#define LZW_HPP

#include <string>

// Comprime uma string qualquer usando LZW com codigos de 12 bits e limpeza de dicionario
std::string comprimirLZW(const std::string& entrada);

// Descomprime uma string gerada por comprimirLZW
std::string descomprimirLZW(const std::string& entrada);

#endif // LZW_HPP
