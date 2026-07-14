#pragma once

#include <vector>
#include <string>
#include <set>
#include <map>

using Grammar = std::map<std::string, std::vector<std::vector<std::string>>>;
/* Exemplo de como Grammar fica estruturado:

ATRIBSTAT -> LVALUE = ATRIBSTAT_REST
ATRIBSTAT_REST -> EXPRESSION
ATRIBSTAT_REST -> ALLOCEXPRESSION

{
    "ATRIBSTAT": [
        ["LVALUE", "=", "ATRIBSTAT_REST"] 
    ],

    "ATRIBSTAT_REST": [
        ["EXPRESSION"],
        ["ALLOCEXPRESSION"]
    ]
}
*/

using TableKey = std::pair<std::string, std::string>;
using TableValue = std::vector<std::string>;
using ParsingTable = std::map<TableKey, TableValue>;

extern std::map<std::string, std::set<std::string>> first_sets; // Conjunto de firsts
extern std::map<std::string, std::set<std::string>> follow_sets; // Conjunto de follows

bool isTerminal(const std::string& symbol);
Grammar load_grammar(const std::string& path);
std::set<std::string> calculate_first_of_sequence(const std::vector<std::string>& sequence);
void calculate_all_first_sets(const Grammar& grammar);
void calculate_follow_sets(const Grammar& grammar, const std::string& start_symbol);

ParsingTable build_parsing_table(const Grammar& grammar);
void print_parsing_table(const ParsingTable& table);