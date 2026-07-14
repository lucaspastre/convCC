#include "parser.hpp"
#include <iostream>

Parser::Parser(Lexer* lex, SymbolTable* st, const ParsingTable& table) 
    : lexer(lex), sym_table(st), parsing_table(table), loop_depth(0) {
    
    parse_stack.push("$");
    parse_stack.push("PROGRAM");
}

std::string Parser::token_to_string(const Token& token) {
    if (token.type == TokenType::IDENTIFIER)   return "ident";
    if (token.type == TokenType::INT_CONST)    return "int_constant";
    if (token.type == TokenType::FLOAT_CONST)  return "float_constant";
    if (token.type == TokenType::STRING_CONST) return "string_constant";
    if (token.type == TokenType::END_OF_FILE)  return "$";
    return token.lexeme;
}

void Parser::report_syntax_error(const std::string& expected, const std::string& found) {
    std::cerr << "\033[1;31m[ERRO SINTATICO]\033[0m Linha " << current_token.line 
              << ", Coluna " << current_token.column << ": "
              << "Esperava '" << expected << "', mas encontrou '" << found 
              << "' (lexema: " << current_token.lexeme << ")\n";
    exit(1); 
}

void Parser::parse() {
    std::cout << "--- INICIANDO ANALISE SINTATICA, SEMANTICA E GCI ---\n";
    
    // Variável para proteger o nome da função atual durante a leitura dos parâmetros
    std::string current_func_name = ""; 
    
    current_token = lexer->get_next_token();

    while (!parse_stack.empty()) {
        std::string topo = parse_stack.top();
        std::string token_atual_str = token_to_string(current_token);

        if (topo == "@DECLARE_VAR") {
            parse_stack.pop();
            if (!semantic_stack.empty()) semantic_stack.pop();

            if (!sym_table->declare_symbol(last_ident, last_type, last_ident_line, last_ident_column)) {
                std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << last_ident_line 
                          << ", Coluna " << last_ident_column << ": "
                          << "Variavel '" << last_ident << "' ja foi declarada neste escopo!\n";
                exit(1);
            }

            if (in_func_decl) {
                current_decl_params.push_back(last_type);
            }
            continue;
        }

        if (topo == "@END_FUNC_DECL") {
            parse_stack.pop();
            // Utilizando o nome da função protegido em vez do last_ident
            sym_table->set_func_params(current_func_name, current_decl_params);
            in_func_decl = false;
            continue;
        }

        if (topo == "@ATRIB") {
            parse_stack.pop();
            
            if (semantic_stack.size() < 2) continue; 
            
            auto expr_node = std::move(semantic_stack.top()); semantic_stack.pop();
            auto target_node = std::move(semantic_stack.top()); semantic_stack.pop();
            
            // Forçamos a chamada do evaluate_type() para ativar as verificações
            // de tipos, chamadas de funções e declarações de variáveis
            std::string expr_type = expr_node->evaluate_type(sym_table);
            std::string target_type = target_node->evaluate_type(sym_table);

            FuncCallNode* is_call = dynamic_cast<FuncCallNode*>(expr_node.get());
            
            if (!is_call) {
                if (target_type != expr_type) {
                    std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << target_node->line 
                              << ", Coluna " << target_node->column 
                              << ": Incompatibilidade na atribuicao. Alvo: '" 
                              << target_type << "', Expressao: '" << expr_type << "'!\n";
                    exit(1);
                }
            }

            IdentNode* target_ident = dynamic_cast<IdentNode*>(target_node.get());
            BinaryOpNode* is_math_op = dynamic_cast<BinaryOpNode*>(expr_node.get());
            
            if (is_math_op) {
                std::cout << "\n--- AST DA EXPRESSAO ARITMETICA (Pre-ordem) ---\n";
                expr_node->print_pre_order();
                std::cout << "\n-----------------------------------------------\n";
            }

            std::string expr_place = expr_node->generate_code(cg);
            
            if (target_ident) {
                cg.emit(target_ident->name + " = " + expr_place);
            }
            continue;
        }

        if (topo == "@MAKE_BINOP") {
            parse_stack.pop();
            
            auto right = std::move(semantic_stack.top()); semantic_stack.pop();
            auto left = std::move(semantic_stack.top()); semantic_stack.pop();
            std::string op = op_stack.top(); op_stack.pop();
            
            auto new_node = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right));
            new_node->evaluate_type(sym_table); 
            semantic_stack.push(std::move(new_node));
            continue; 
        }

        if (topo == "@ENTER_LOOP") {
            parse_stack.pop();
            loop_depth++;
            continue;
        }
        if (topo == "@EXIT_LOOP") {
            parse_stack.pop();
            loop_depth--;
            continue;
        }

        if (topo == "@DECLARE_FUNC") {
            parse_stack.pop();
            if (!semantic_stack.empty()) semantic_stack.pop();

            if (!sym_table->declare_symbol(last_ident, "function", last_ident_line, last_ident_column)) {
                std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << last_ident_line 
                          << ", Coluna " << last_ident_column << ": "
                          << "Identificador '" << last_ident << "' ja foi declarado neste escopo!\n";
                exit(1);
            }
            
            // Congela o nome da função antes que last_ident seja substituído pelos parâmetros
            current_func_name = last_ident; 
            continue;
        }

        if (topo == "@ENTER_SCOPE") {
            parse_stack.pop();
            sym_table->enter_scope();
            continue;
        }
        if (topo == "@EXIT_SCOPE") {
            parse_stack.pop();
            sym_table->exit_scope();
            continue;
        }

        if (topo == "@CALL_BEGIN") {
            parse_stack.pop();
            call_func_name = last_ident;
            call_args.clear();
            if (!semantic_stack.empty()) semantic_stack.pop(); 
            in_call_args = true;
            continue;
        }
        if (topo == "@CALL_END") {
            parse_stack.pop();
            in_call_args = false;
            for (size_t i = 0; i < call_args.size(); ++i) {
                if (!semantic_stack.empty()) semantic_stack.pop(); 
            }
            semantic_stack.push(std::make_unique<FuncCallNode>(call_func_name, call_args, current_token.line, current_token.column));
            continue;
        }

        if (topo == "@PRINT") {
            parse_stack.pop();
            if (!semantic_stack.empty()) {
                auto expr_node = std::move(semantic_stack.top()); semantic_stack.pop();
                
                // Ativamos a checagem semântica aqui para o print
                expr_node->evaluate_type(sym_table);
                
                BinaryOpNode* is_math_op = dynamic_cast<BinaryOpNode*>(expr_node.get());
                if (is_math_op) {
                    std::cout << "\n--- AST DA EXPRESSAO ARITMETICA (Pre-ordem) ---\n";
                    expr_node->print_pre_order();
                    std::cout << "\n-----------------------------------------------\n";
                }
                std::string place = expr_node->generate_code(cg);
                cg.emit("print " + place);
            }
            continue;
        }

        if (topo == "@READ") {
            parse_stack.pop();
            if (!semantic_stack.empty()) {
                auto target_node = std::move(semantic_stack.top()); semantic_stack.pop();
                IdentNode* target_ident = dynamic_cast<IdentNode*>(target_node.get());
                if (target_ident) cg.emit(target_ident->name + " = read()");
            }
            continue;
        }

        if (topo == "@RETURN") {
            parse_stack.pop();
            cg.emit("return");
            continue;
        }

        if (topo == "@IF_TEST") {
            parse_stack.pop();
            if (!semantic_stack.empty()) {
                auto expr_node = std::move(semantic_stack.top()); semantic_stack.pop();
                
                // Ativamos a checagem semântica aqui para a expressão do if
                expr_node->evaluate_type(sym_table);
                
                BinaryOpNode* is_math_op = dynamic_cast<BinaryOpNode*>(expr_node.get());
                if (is_math_op) {
                    std::cout << "\n--- AST DA EXPRESSAO ARITMETICA (Pre-ordem) ---\n";
                    expr_node->print_pre_order();
                    std::cout << "\n-----------------------------------------------\n";
                }
                std::string place = expr_node->generate_code(cg);
                std::string Lfalse = cg.new_label();
                cg.emit("iffalse " + place + " goto " + Lfalse);
                if_label_stack.push(Lfalse);
            }
            continue;
        }
        if (topo == "@IF_ELSE_BEGIN") {
            parse_stack.pop();
            std::string Lfalse = if_label_stack.top(); if_label_stack.pop();
            std::string Lend = cg.new_label();
            if_end_label_stack.push(Lend);
            cg.emit("goto " + Lend);
            cg.emit(Lfalse + ":");
            continue;
        }
        if (topo == "@IF_END") {
            parse_stack.pop();
            std::string Lend = if_end_label_stack.top(); if_end_label_stack.pop();
            cg.emit(Lend + ":");
            continue;
        }
        if (topo == "@IF_NOELSE") {
            parse_stack.pop();
            std::string Lfalse = if_label_stack.top(); if_label_stack.pop();
            cg.emit(Lfalse + ":");
            continue;
        }

        if (topo == "@FOR_SETUP") {
            parse_stack.pop();
            std::string Ltest = cg.new_label();
            std::string Lbody = cg.new_label();
            std::string Lend = cg.new_label();
            for_ltest_stack.push(Ltest);
            for_lbody_stack.push(Lbody);
            for_lend_stack.push(Lend);
            cg.emit("goto " + Ltest);
            cg.emit(Lbody + ":");
            continue;
        }
        if (topo == "@FOR_TEST_BEGIN") {
            parse_stack.pop();
            cg.begin_capture();
            continue;
        }
        if (topo == "@FOR_TEST_END") {
            parse_stack.pop();
            if (!semantic_stack.empty()) {
                auto expr_node = std::move(semantic_stack.top()); semantic_stack.pop();
                
                // Ativamos a checagem semântica aqui para a expressão do for
                expr_node->evaluate_type(sym_table);
                
                std::string place = expr_node->generate_code(cg);
                cg.emit("iffalse " + place + " goto " + for_lend_stack.top());
                cg.emit("goto " + for_lbody_stack.top());
            }
            for_test_buf_stack.push(cg.end_capture());
            continue;
        }
        if (topo == "@FOR_INCR_BEGIN") {
            parse_stack.pop();
            cg.begin_capture();
            continue;
        }
        if (topo == "@FOR_INCR_END") {
            parse_stack.pop();
            for_incr_buf_stack.push(cg.end_capture());
            continue;
        }
        if (topo == "@FOR_END") {
            parse_stack.pop();
            std::vector<std::string> incr_code = for_incr_buf_stack.top(); for_incr_buf_stack.pop();
            std::vector<std::string> test_code = for_test_buf_stack.top(); for_test_buf_stack.pop();
            cg.emit_all(incr_code);
            cg.emit(for_ltest_stack.top() + ":");
            cg.emit_all(test_code);
            cg.emit(for_lend_stack.top() + ":");
            for_ltest_stack.pop();
            for_lbody_stack.pop();
            for_lend_stack.pop();
            continue;
        }

        if (current_token.type == TokenType::INVALID_TOKEN) {
            std::cerr << "\n\033[1;33m[ERRO LEXICO]\033[0m Linha " << current_token.line 
                      << ", Coluna " << current_token.column 
                      << ": Token invalido encontrado.\n";
            exit(1);
        }

        if (topo == token_atual_str) {
            
            if (topo == "break") {
                if (loop_depth == 0) {
                    std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << current_token.line 
                              << ", Coluna " << current_token.column << ": "
                              << "Comando 'break' fora do escopo de um comando de repeticao!\n";
                    exit(1);
                }
                cg.emit("goto " + for_lend_stack.top());
            }

            if (topo == "{") sym_table->enter_scope();
            else if (topo == "}") sym_table->exit_scope();

            if (topo == "int" || topo == "float" || topo == "string") {
                last_type = current_token.lexeme;
            } else if (topo == "ident") {
                last_ident = current_token.lexeme;
                last_ident_line = current_token.line;
                last_ident_column = current_token.column;
                semantic_stack.push(std::make_unique<IdentNode>(current_token.lexeme, current_token.line, current_token.column));
                if (in_call_args) call_args.push_back(current_token.lexeme);
            } else if (topo == "int_constant" || topo == "float_constant") {
                semantic_stack.push(std::make_unique<NumberNode>(current_token.lexeme, current_token.line, current_token.column));
            } else if (topo == "string_constant") {
                semantic_stack.push(std::make_unique<StringNode>(current_token.lexeme, current_token.line, current_token.column));
            } else if (topo == "+" || topo == "-" || topo == "*" || topo == "/" || topo == "%" || 
                       topo == "<" || topo == "<=" || topo == ">" || topo == ">=" || 
                       topo == "==" || topo == "!=") {
                op_stack.push(current_token.lexeme);
            }

            parse_stack.pop();
            if (topo != "$") current_token = lexer->get_next_token();
        } 
        else if (isTerminal(topo)) {
            report_syntax_error(topo, token_atual_str);
        } 
        
        else {
            TableKey chave = {topo, token_atual_str};

            if (parsing_table.find(chave) != parsing_table.end()) {
                std::vector<std::string> regra = parsing_table[chave];
                parse_stack.pop();

                if (topo == "ATRIBSTAT" && regra.size() > 0 && regra[0] == "LVALUE") {
                    parse_stack.push("@ATRIB"); 
                    for (int i = regra.size() - 1; i >= 0; --i) {
                        parse_stack.push(regra[i]);
                    }
                    continue;
                }

                if (topo == "FORSTAT" && regra.size() > 0 && regra[0] == "for") {
                    parse_stack.push("@EXIT_LOOP");
                    parse_stack.push("@FOR_END");
                    parse_stack.push(regra[8]); 
                    parse_stack.push(regra[7]); 
                    parse_stack.push("@FOR_INCR_END");
                    parse_stack.push(regra[6]); 
                    parse_stack.push("@FOR_INCR_BEGIN");
                    parse_stack.push(regra[5]); 
                    parse_stack.push("@FOR_TEST_END");
                    parse_stack.push(regra[4]); 
                    parse_stack.push("@FOR_TEST_BEGIN");
                    parse_stack.push("@FOR_SETUP");
                    parse_stack.push(regra[3]); 
                    parse_stack.push(regra[2]); 
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 
                    parse_stack.push("@ENTER_LOOP"); 
                    continue;
                }

                if (topo == "IFSTAT" && regra.size() > 0 && regra[0] == "if") {
                    parse_stack.push(regra[7]); 
                    parse_stack.push(regra[6]); 
                    parse_stack.push(regra[5]); 
                    parse_stack.push(regra[4]); 
                    parse_stack.push(regra[3]); 
                    parse_stack.push("@IF_TEST");
                    parse_stack.push(regra[2]); 
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "IFSTAT_ELSE") {
                    if (regra.size() > 0 && regra[0] == "else") {
                        parse_stack.push("@IF_END");
                        parse_stack.push(regra[3]); 
                        parse_stack.push(regra[2]); 
                        parse_stack.push(regra[1]); 
                        parse_stack.push("@IF_ELSE_BEGIN");
                        parse_stack.push(regra[0]); 
                    } else {
                        parse_stack.push("@IF_NOELSE");
                    }
                    continue;
                }

                if (topo == "PRINTSTAT" && regra.size() > 0 && regra[0] == "print") {
                    parse_stack.push("@PRINT");
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "READSTAT" && regra.size() > 0 && regra[0] == "read") {
                    parse_stack.push("@READ");
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "RETURNSTAT" && regra.size() > 0 && regra[0] == "return") {
                    parse_stack.push("@RETURN");
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "FUNCDEF" && regra.size() > 0 && regra[0] == "def") {
                    parse_stack.push("@EXIT_SCOPE");
                    parse_stack.push(regra[7]); 
                    parse_stack.push(regra[6]); 
                    parse_stack.push(regra[5]); 
                    parse_stack.push("@END_FUNC_DECL"); 
                    parse_stack.push(regra[4]); 
                    parse_stack.push(regra[3]); 
                    parse_stack.push("@ENTER_SCOPE");
                    parse_stack.push(regra[2]); 
                    parse_stack.push("@DECLARE_FUNC");
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 

                    in_func_decl = true;
                    current_decl_params.clear();
                    continue;
                }

                if (topo == "PARAMLIST" && regra.size() > 0 && regra[0] == "TYPE") {
                    parse_stack.push(regra[2]); 
                    parse_stack.push("@DECLARE_VAR");
                    parse_stack.push(regra[1]); 
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "IDENT_FACTOR_REST" && regra.size() > 0 && regra[0] == "(") {
                    parse_stack.push("@CALL_END");
                    parse_stack.push(regra[2]); 
                    parse_stack.push(regra[1]); 
                    parse_stack.push("@CALL_BEGIN");
                    parse_stack.push(regra[0]); 
                    continue;
                }

                if (topo == "VARDECL" && regra.size() > 0 && regra[0] == "TYPE") {
                    parse_stack.push("VARDECL_ARRAY");
                    parse_stack.push("@DECLARE_VAR"); 
                    parse_stack.push("ident");
                    parse_stack.push("TYPE");
                    continue;
                }

                if (topo == "NUMEXPRESSION_LINHA" && regra.size() > 0 && regra[0] == "ADDOP") {
                    parse_stack.push("NUMEXPRESSION_LINHA");
                    parse_stack.push("@MAKE_BINOP");
                    parse_stack.push("TERM");
                    parse_stack.push("ADDOP");
                    continue; 
                }
                if (topo == "TERM_LINHA" && regra.size() > 0 && regra[0] == "MULOP") {
                    parse_stack.push("TERM_LINHA");
                    parse_stack.push("@MAKE_BINOP");
                    parse_stack.push("UNARYEXPR");
                    parse_stack.push("MULOP");
                    continue;
                }
                if (topo == "EXPRESSION_OPT" && regra.size() > 0 && regra[0] == "RELOP") {
                    parse_stack.push("@MAKE_BINOP");
                    parse_stack.push("NUMEXPRESSION");
                    parse_stack.push("RELOP");
                    continue;
                }

                if (regra.size() > 0 && regra[0] != "epsilon") {
                    for (int i = regra.size() - 1; i >= 0; --i) {
                        parse_stack.push(regra[i]);
                    }
                }
            } 
            else {
                report_syntax_error("Transicao valida para " + topo, token_atual_str);
            }
        }
    }

    std::cout << "\n\033[1;32mSUCESSO: O codigo fonte esta sintaticamente correto!\033[0m\n";
    std::cout << "\033[1;32mSUCESSO: As expressoes aritmeticas sao validas!\033[0m\n";
    std::cout << "\033[1;32mSUCESSO: As declaracoes das variaveis por escopo sao validas!\033[0m\n";
    std::cout << "\033[1;32mSUCESSO: Todo break esta no escopo de um for!\033[0m\n";
    
    cg.print_code();
}