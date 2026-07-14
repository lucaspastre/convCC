#include "LL1_utils.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>

std::map<std::string, std::set<std::string>> first_sets;
std::map<std::string, std::set<std::string>> follow_sets;

// Função auxiliar para ver se é um terminal
bool isTerminal(const std::string& symbol) {
    if (symbol == "epsilon") 
        return true;
    for (char character : symbol) {
        if (std::isupper(character)) 
            return false;
    }
    return true;
}

// Carrega o arquivo .txt
Grammar load_grammar(const std::string& path) {
    Grammar grammar;
    std::ifstream file(path);
    std::string line;

    if (!file.is_open()) {
        std::cerr << "Erro ao abrir o arquivo da gramatica em: " << path << "\n";
        exit(1);
    }

    while (std::getline(file, line)) {
        if (line.empty()) 
            continue;

        std::stringstream lineStream(line);
        std::string nonTerminal, arrow, symbol;
        
        lineStream >> nonTerminal >> arrow; 
        
        std::vector<std::string> productionRule;
        while (lineStream >> symbol) {
            productionRule.push_back(symbol);
        }
        
        grammar[nonTerminal].push_back(productionRule);
    }
    return grammar;
}

/*
O conjunto FIRST(X) contém todos os símbolos terminais que podem aparecer 
na primeira posição de qualquer string derivada do símbolo X.

Regras:
1) Se X é um terminal, então FIRST(X) = {X}.
2) Se existe uma produção X -> ε, adicionamos ε a FIRST(X).
3) Se existe uma produção X -> Y1 Y2 ... Yk:
    a) Adicionamos todos os elementos de FIRST(Y1), exceto ε, em FIRST(X).
    b) Se Y1 pode derivar ε, adicionamos FIRST(Y2), exceto ε, e assim por diante.
    c) Se TODOS os Y1...Yk podem derivar ε, adicionamos ε a FIRST(X).
*/
std::set<std::string> calculate_first_of_sequence(const std::vector<std::string>& sequence) {
    std::set<std::string> result;

    if (sequence.empty()) 
        return result;

    for (const std::string& symbol : sequence) {
        if (isTerminal(symbol)) {
            // Achou um terminal, adiciona e para a busca nesta sequência
            result.insert(symbol);
            break;
        } else {
            // É um não-terminal, então pega o FIRST dele
            bool derives_epsilon = false;
            for (const std::string& f : first_sets[symbol]) {
                if (f == "epsilon") {
                    derives_epsilon = true;
                } else {
                    result.insert(f);
                }
            }
            // Se este símbolo não pode virar ε, os próximos símbolos 
            // da sequência nunca serão os "primeiros", então paramos
            if (!derives_epsilon) 
                break; 
            
            // Chegamos no final da sequência e todos os símbolos anteriores 
            // podiam virar ε. Logo, a sequência inteira pode virar ε.
            if (symbol == sequence.back() && derives_epsilon) {
                result.insert("epsilon");
            }
        }
    }
    return result;
}

// Itera sobre toda a gramática para gerar os conjuntos FIRST
void calculate_all_first_sets(const Grammar& grammar) {
    bool changed;
    do {
        changed = false;
        for (const auto& [nonTerminal, productionRules] : grammar) {
            size_t old_size = first_sets[nonTerminal].size();
            for (const auto& rule : productionRules) {
                std::set<std::string> firstOfRule = calculate_first_of_sequence(rule);
                for (const auto& token : firstOfRule) {
                    first_sets[nonTerminal].insert(token);
                }
            }
            if (first_sets[nonTerminal].size() > old_size) changed = true;
        }
    } while (changed);
}

/*
O conjunto FOLLOW(A) contém todos os terminais que podem aparecer 
imediatamente à direita do Não-Terminal A em alguma derivação válida.

Regras:
1) Para o símbolo inicial da gramática, adicionamos o marcador de fim de 
arquivo '$' ao seu FOLLOW.

2) Para cada produção no formato A -> alpha B beta:
    - Tudo que está em FIRST(beta), exceto ε, entra em FOLLOW(B).

3) Se a produção é A -> alpha B OU se A -> alpha B beta 
e beta pode derivar ε:
    - Tudo que está em FOLLOW(A) entra em FOLLOW(B).

*/
void calculate_follow_sets(const Grammar& grammar, const std::string& start_symbol) {
    // Inicializa o FOLLOW do símbolo inicial com o marcador de fim de arquivo '$'
    follow_sets[start_symbol].insert("$"); 

    bool changed;
    do {
        changed = false;
        for (const auto& [A, productions] : grammar) {
            for (const auto& rule : productions) {
                for (size_t i = 0; i < rule.size(); ++i) {
                    std::string B = rule[i];

                    // FOLLOW só se calcula para não-terminais
                    if (isTerminal(B)) 
                        continue;

                    size_t old_size = follow_sets[B].size();

                    // Pega tudo que vem depois do símbolo B na regra atual
                    std::vector<std::string> beta(rule.begin() + i + 1, rule.end());
                    std::set<std::string> first_beta;
                    
                    // Descobre o que vem à direita
                    if (beta.empty()) {
                        first_beta.insert("epsilon");
                    } else {
                        first_beta = calculate_first_of_sequence(beta);
                    }

                    // Adiciona FIRST(beta) no FOLLOW(B)
                    for (const auto& f : first_beta) {
                        if (f != "epsilon") follow_sets[B].insert(f);
                    }

                    // Se beta pode ser vazio, herda o FOLLOW de A
                    if (first_beta.count("epsilon")) {
                        for (const auto& f : follow_sets[A]) {
                            follow_sets[B].insert(f);
                        }
                    }

                    if (follow_sets[B].size() > old_size) 
                        changed = true;
                }
            }
        }
    } while (changed);
}

// Construção da tabela de reconhecimento sintático
ParsingTable build_parsing_table(const Grammar& grammar) {
    ParsingTable table;

    for (const auto& [nonTerminal, productionRules] : grammar) {
        for (const auto& rule : productionRules) {
            std::set<std::string> firstOfRule = calculate_first_of_sequence(rule);

            for (const auto& token : firstOfRule) {
                if (token != "epsilon") {
                    table[{nonTerminal, token}] = rule; 
                }
            }

            if (firstOfRule.count("epsilon")) {
                for (const auto& token : follow_sets[nonTerminal]) {
                    table[{nonTerminal, token}] = rule;
                }
            }
        }
    }
    return table;
}

void print_parsing_table(const ParsingTable& table) {
    std::cout << "\n--- TABELA DE RECONHECIMENTO SINTATICO LL(1) ---\n";
    std::cout << "Total de transicoes geradas: " << table.size() << "\n\n";

    for (const auto& [chave, regra] : table) {
        std::cout << "M[" << chave.first << ", " << chave.second << "] = " 
                  << chave.first << " -> ";
        for (const auto& simbolo : regra) {
            std::cout << simbolo << " ";
        }
        std::cout << "\n";
    }
    std::cout << "------------------------------------------------\n\n";
}