#include <iostream>
#include "syntactic/LL1_utils.hpp"
#include "syntactic/parser.hpp"
#include "lexical/lexer.hpp"
#include "lexical/symbol_table.hpp"

int main(int argc, char* argv[]) {
    std::string sourceFile = (argc > 1) ? argv[1] : "tests/teste.xpp";
    std::string grammarFile = "grammar/convcc-2026-1.txt";

    std::cout << "[SETUP] Carregando a gramatica...\n";
    Grammar grammar = load_grammar(grammarFile);
    calculate_all_first_sets(grammar);
    calculate_follow_sets(grammar, "PROGRAM"); 
    
    std::cout << "[SETUP] Construindo a Tabela LL(1)...\n";
    ParsingTable parsingTable = build_parsing_table(grammar);
    print_parsing_table(parsingTable);

    std::cout << "[SETUP] Inicializando Tabela de Simbolos e Lexer...\n";
    SymbolTable symTab;
    Lexer lexer(sourceFile, &symTab);

    std::cout << "[SETUP] Inicializando o Parser...\n\n";
    Parser parser(&lexer, &symTab, parsingTable);

    // Dá o play na compilação
    parser.parse();

    // Imprime a tabela de símbolos no final
    symTab.print_all_symbols();

    return 0;
}