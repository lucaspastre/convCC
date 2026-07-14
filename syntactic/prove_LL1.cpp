#include "LL1_utils.hpp"
#include <iostream>
#include <algorithm>

/*
Teorema para provar que a gramática está em LL(1):

Se temos um Não-Terminal A com duas regras distintas (A -> alpha | beta),
as seguintes condições DEVEM ser verdadeiras:

Condição 1: FIRST(alpha) ∩ FIRST(beta) == VAZIO

Condição 2: Se alpha pode derivar ε: FOLLOW(A) ∩ FIRST(beta) == VAZIO
*/
void check_LL1(const Grammar& grammar) {
    bool is_LL1 = true;

    for (const auto& [A, productions] : grammar) {
        if (productions.size() <= 1) 
            continue;

        for (size_t i = 0; i < productions.size(); ++i) {
            for (size_t j = i + 1; j < productions.size(); ++j) {
                std::set<std::string> first_alpha = calculate_first_of_sequence(productions[i]);
                std::set<std::string> first_beta = calculate_first_of_sequence(productions[j]);

                // Verifica a Condição 1
                std::vector<std::string> intersect;
                std::set_intersection(first_alpha.begin(), first_alpha.end(),
                                      first_beta.begin(), first_beta.end(),
                                      std::back_inserter(intersect));

                if (!intersect.empty()) {
                    is_LL1 = false;
                    std::cout << "[ERRO] Violacao em " << A << ": Conflito FIRST/FIRST nos simbolos: ";
                    for (const auto& s : intersect) std::cout << s << " ";
                    std::cout << "\n";
                }

                // Verifica a Condição 2 (Se alpha -> ε)
                if (first_alpha.count("epsilon")) {
                    std::vector<std::string> follow_intersect;
                    std::set_intersection(follow_sets[A].begin(), follow_sets[A].end(),
                                          first_beta.begin(), first_beta.end(),
                                          std::back_inserter(follow_intersect));
                    if (!follow_intersect.empty()) {
                        is_LL1 = false;
                        std::cout << "[ERRO] Violacao em " << A << ": Conflito FIRST/FOLLOW nos simbolos: ";
                        for (const auto& s : follow_intersect) std::cout << s << " ";
                        std::cout << "\n";
                    }
                }
                
                // Verifica a Condição 2 (Se beta -> ε)
                if (first_beta.count("epsilon")) {
                    std::vector<std::string> follow_intersect;
                    std::set_intersection(follow_sets[A].begin(), follow_sets[A].end(),
                                          first_alpha.begin(), first_alpha.end(),
                                          std::back_inserter(follow_intersect));
                    if (!follow_intersect.empty()) {
                        is_LL1 = false;
                        std::cout << "[ERRO] Violacao em " << A << ": Conflito FIRST/FOLLOW nos simbolos: ";
                        for (const auto& s : follow_intersect) std::cout << s << " ";
                        std::cout << "\n";
                    }
                }
            }
        }
    }

    if (is_LL1) {
        std::cout << "Gramática é LL(1).\n";
    } else {
        std::cout << "----------------------------------\n";
        std::cout << "A gramatica não é LL(1). Observe as regras indicadas acima.\n";
    }
}

int main() {
    Grammar grammar = load_grammar("../grammar/convcc-2026-1.txt");

    std::cout << "Calculando conjuntos FIRST e FOLLOW...\n";
    calculate_all_first_sets(grammar);
    calculate_follow_sets(grammar, "PROGRAM"); 

    check_LL1(grammar);
    return 0;
}