#ifndef COMPRESSAO_HPP
#define COMPRESSAO_HPP

#include <string>

// Codigos dos metodos conforme especificado no enunciado (0 = Huffman, 1 = LZW)
const int METODO_HUFFMAN = 0;
const int METODO_LZW = 1;

// Define o diretorio onde ficam medquad.txt / medquad.csv, medquadComp.bin e medquadDesc.txt
void definirDiretorioDados(const std::string& diretorio);
std::string obterDiretorioDados();

// Funcoes publicas obrigatorias da Etapa 1
std::string comprime(std::string str, int metodo);
std::string descomprime(std::string str, int metodo);
void comprime(int metodo);
void descomprime(int metodo);

#endif // COMPRESSAO_HPP
