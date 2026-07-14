# ConvCC

O **ConvCC** é um compilador para a linguagem **ConvCC-2026-1**, desenvolvido em C++. O projeto implementa as principais etapas do processo de compilação, incluindo análise léxica, análise sintática, análise semântica e geração de código intermediário.

A partir de um arquivo de entrada contendo um programa escrito na linguagem, o compilador valida sua estrutura, identifica possíveis erros e, quando a compilação é bem-sucedida, produz as estruturas e representações geradas ao longo das diferentes fases do processo.

## Requisitos

- g++ (C++17)
- make

## Build

```bash
make
```

Gera o executável `convcc`.

## Uso

```bash
./convcc caminho/para/arquivo.txt
```

## Rodando os testes

Testes principais:

```bash
make programa_1
make programa_2
make programa_3
```

Rodar um teste específico (qualquer arquivo `.txt` dentro de `tests/`):

```bash
make <nome-do-teste>
```

Exemplo:

```bash
make else-sem-if
```

Rodar todos os testes de uma vez:

```bash
make run-tests
```

## Limpeza

```bash
make clean
```

Remove os binários e arquivos objeto gerados.