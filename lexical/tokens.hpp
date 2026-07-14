#pragma once
#include <string>

enum class TokenType {
    // Palavras Reservadas
    KW_INT, KW_FLOAT, KW_STRING, KW_DEF, KW_PRINT, 
    KW_READ, KW_RETURN, KW_IF, KW_ELSE, KW_FOR, 
    KW_NEW, KW_BREAK, KW_NULL,

    // Identificadores e Literais
    IDENTIFIER, INT_CONST, FLOAT_CONST, STRING_CONST,

    // Operadores
    OP_PLUS, OP_MINUS, OP_MULT, OP_DIV, OP_MOD,
    OP_LESS, OP_GREATER, OP_LESS_EQ, OP_GREATER_EQ, 
    OP_EQUAL, OP_NOT_EQUAL, OP_ASSIGN,

    // Delimitadores
    SYM_SEMICOLON, SYM_COMMA, SYM_LPAREN, SYM_RPAREN, 
    SYM_LBRACE, SYM_RBRACE, SYM_LBRACKET, SYM_RBRACKET,

    // Controle e Erros
    END_OF_FILE,    // $
    INVALID_TOKEN   // Para erros léxicos
};

// A estrutura que é enviada para o Parser
struct Token {
    TokenType type;
    std::string lexeme; // O texto lido
    int line;
    int column;
};