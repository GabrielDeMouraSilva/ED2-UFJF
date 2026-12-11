# Trabalho Pratico - DCC012 (Estruturas de Dados II)

Implementacao em C++ e analise comparativa dos algoritmos de compressao **Huffman** e **LZW** aplicados ao dataset `medquad.csv`.

## Integrantes

- Alexssandro da Silva Sodre - 202565501B
- Gabriel de Moura Silva - 202565503B
- Gustavo Inocencio Aquino da Silva - 202565505B

## Compilacao (Linux / g++)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/*.cpp -o programa
```

Ou usando `make`:

```bash
make
```

## Execucao

```bash
./programa /caminho/para/dados/ 1000
```

Obs.: o dataset (`medquad.csv`) e os arquivos binarios gerados nao sao versionados no repositorio.
