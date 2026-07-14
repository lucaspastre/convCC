#include "lexer.hpp"
#include <iostream>
#include <cctype>

Lexer::Lexer(const std::string& filePath, SymbolTable* symTab) 
    : symbolTable(symTab), currentLine(1), currentColumn(0), currentChar(' ') {
    
    sourceFile.open(filePath);
    if (!sourceFile.is_open()) {
        std::cerr << "Erro fatal: Nao foi possivel abrir o arquivo fonte " << filePath << "\n";
        exit(1);
    }

    // Inicializa o dicionário de palavras reservadas
    keywords = {
        {"int", TokenType::KW_INT}, {"float", TokenType::KW_FLOAT},
        {"string", TokenType::KW_STRING}, {"def", TokenType::KW_DEF},
        {"print", TokenType::KW_PRINT}, {"read", TokenType::KW_READ},
        {"return", TokenType::KW_RETURN}, {"if", TokenType::KW_IF},
        {"else", TokenType::KW_ELSE}, {"for", TokenType::KW_FOR},
        {"new", TokenType::KW_NEW}, {"break", TokenType::KW_BREAK},
        {"null", TokenType::KW_NULL}
    };

    advance();
}

Lexer::~Lexer() {
    if (sourceFile.is_open()) {
        sourceFile.close();
    }
}

// Leitura de caractere por caractere
void Lexer::advance() {
    if (sourceFile.get(currentChar)) {
        if (currentChar == '\n') {
            currentLine++;
            currentColumn = 0;
        } else {
            currentColumn++;
        }
    } else {
        currentChar = '\0'; // Fim de Arquivo (EOF)
    }
}

void Lexer::skip_whitespace() {
    while (currentChar != '\0' && std::isspace(currentChar)) {
        advance();
    }
}

// Diagrama de Transição
Token Lexer::get_next_token() {
    skip_whitespace();

    // Se chegou no fim do arquivo, retorna o token de parada '$'
    if (currentChar == '\0') {
        return {TokenType::END_OF_FILE, "EOF", currentLine, currentColumn};
    }

    // Guardamos onde o token começou para reportar na Tabela de Símbolos
    int startLine = currentLine;
    int startColumn = currentColumn;
    std::string lexeme = "";

    // ESTADO 1: Identificadores e Palavras Reservadas (começa com letra)
    if (std::isalpha(currentChar)) {
        while (std::isalnum(currentChar) || currentChar == '_') {
            lexeme += currentChar;
            advance();
        }
        
        // Verifica se o caminho levou a uma palavra reservada
        if (keywords.find(lexeme) != keywords.end()) {
            return {keywords[lexeme], lexeme, startLine, startColumn};
        }
        
        // Se não é reservada, então é um IDENTIFICADOR
        // Registra na tabela de símbolos
        symbolTable->add_occurrence(lexeme, startLine, startColumn);
        return {TokenType::IDENTIFIER, lexeme, startLine, startColumn};
    }

    // ESTADO 2: Números Constantes (Inteiros e Floats)
    if (std::isdigit(currentChar)) {
        bool isFloat = false;
        while (std::isdigit(currentChar) || currentChar == '.') {
            if (currentChar == '.') {
                if (isFloat) break;
                isFloat = true;
            }
            lexeme += currentChar;
            advance();
        }
        if (isFloat) {
            return {TokenType::FLOAT_CONST, lexeme, startLine, startColumn};
        } else {
            return {TokenType::INT_CONST, lexeme, startLine, startColumn};
        }
    }

    // ESTADO 3: Strings
    if (currentChar == '"') {
        lexeme += currentChar;
        advance();
        while (currentChar != '"' && currentChar != '\0') {
            lexeme += currentChar;
            advance();
        }
        if (currentChar == '"') {
            lexeme += currentChar;
            advance(); // Consome o fechamento das aspas
        }
        return {TokenType::STRING_CONST, lexeme, startLine, startColumn};
    }

    // ESTADO 4: Operadores Relacionais com mais de 1 caractere
    if (currentChar == '=') {
        lexeme += currentChar;
        advance();
        if (currentChar == '=') { // Transição para '=='
            lexeme += currentChar; advance();
            return {TokenType::OP_EQUAL, lexeme, startLine, startColumn};
        }
        return {TokenType::OP_ASSIGN, lexeme, startLine, startColumn}; // Transição para '='
    }

    if (currentChar == '<') {
        lexeme += currentChar; 
        advance();
        if (currentChar == '=') { lexeme += currentChar; 
            advance(); 
            return {TokenType::OP_LESS_EQ, lexeme, startLine, startColumn}; }
            
        return {TokenType::OP_LESS, lexeme, startLine, startColumn};
    }

    if (currentChar == '>') {
        lexeme += currentChar; advance();
        if (currentChar == '=') { lexeme += currentChar; 
            advance(); 
            return {TokenType::OP_GREATER_EQ, lexeme, startLine, startColumn}; }

        return {TokenType::OP_GREATER, lexeme, startLine, startColumn};
    }

    if (currentChar == '!') {
        lexeme += currentChar; 
        advance();
        if (currentChar == '=') { lexeme += currentChar; 
            advance(); 
            return {TokenType::OP_NOT_EQUAL, lexeme, startLine, startColumn}; }
            
        return {TokenType::INVALID_TOKEN, lexeme, startLine, startColumn};
    }

    // ESTADO 5: Transições diretas (Operadores Aritméticos e Delimitadores)
    char singleChar = currentChar;
    advance(); // Já consumimos, então avançamos o ponteiro
    std::string charStr(1, singleChar);

    switch (singleChar) {
        case '+': return {TokenType::OP_PLUS, charStr, startLine, startColumn};
        case '-': return {TokenType::OP_MINUS, charStr, startLine, startColumn};
        case '*': return {TokenType::OP_MULT, charStr, startLine, startColumn};
        case '/': return {TokenType::OP_DIV, charStr, startLine, startColumn};
        case '%': return {TokenType::OP_MOD, charStr, startLine, startColumn};
        case ';': return {TokenType::SYM_SEMICOLON, charStr, startLine, startColumn};
        case ',': return {TokenType::SYM_COMMA, charStr, startLine, startColumn};
        case '(': return {TokenType::SYM_LPAREN, charStr, startLine, startColumn};
        case ')': return {TokenType::SYM_RPAREN, charStr, startLine, startColumn};
        case '{': return {TokenType::SYM_LBRACE, charStr, startLine, startColumn};
        case '}': return {TokenType::SYM_RBRACE, charStr, startLine, startColumn};
        case '[': return {TokenType::SYM_LBRACKET, charStr, startLine, startColumn};
        case ']': return {TokenType::SYM_RBRACKET, charStr, startLine, startColumn};
        
        default:
            // Estado de Erro
            return {TokenType::INVALID_TOKEN, charStr, startLine, startColumn};
    }
}