#pragma once

#include <fstream>
#include <string>
#include <unordered_map>
#include "tokens.hpp"
#include "symbol_table.hpp"

class Lexer {
private:
    std::ifstream sourceFile;
    SymbolTable* symbolTable;

    // Controle de posição exata (para tratamento de erros e Tabela de Símbolos)
    int currentLine;
    int currentColumn;
    char currentChar;

    // Mapa para reconhecer Palavras Reservadas
    std::unordered_map<std::string, TokenType> keywords;

    // Função interna que lê estritamente 1 caractere por vez do arquivo
    void advance();
    
    // Pula espaços, tabs e quebras de linha
    void skip_whitespace();

public:
    // O construtor recebe o caminho do arquivo e a tabela de símbolos
    Lexer(const std::string& filePath, SymbolTable* symTab);
    ~Lexer();

    Token get_next_token();
};