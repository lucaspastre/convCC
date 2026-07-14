#pragma once

#include <stack>
#include <string>
#include <memory>
#include <vector>
#include "../lexical/lexer.hpp"
#include "../lexical/symbol_table.hpp"
#include "LL1_utils.hpp"
#include "../semantic/ast.hpp"
#include "../semantic/code_generator.hpp" 

class Parser {
private:
    Lexer* lexer;
    SymbolTable* sym_table; 
    ParsingTable parsing_table;
    Token current_token;
    CodeGenerator cg;

    std::stack<std::string> parse_stack;
    std::stack<std::unique_ptr<ExprNode>> semantic_stack; 
    std::stack<std::string> op_stack;

    std::string last_type;
    std::string last_ident;
    int last_ident_line;
    int last_ident_column;
    
    int loop_depth; 

    bool in_call_args = false;
    std::string call_func_name;
    std::vector<std::string> call_args;

    std::vector<std::string> current_decl_params;
    bool in_func_decl = false;

    std::stack<std::string> if_label_stack;
    std::stack<std::string> if_end_label_stack;

    std::stack<std::string> for_ltest_stack;
    std::stack<std::string> for_lbody_stack;
    std::stack<std::string> for_lend_stack;
    std::stack<std::vector<std::string>> for_test_buf_stack;
    std::stack<std::vector<std::string>> for_incr_buf_stack;

    std::string token_to_string(const Token& token);
    void report_syntax_error(const std::string& expected, const std::string& found);
    
public:
    Parser(Lexer* lex, SymbolTable* st, const ParsingTable& table);
    void parse();
};