#pragma once

#include <string>
#include <map>
#include <vector>
#include <utility>
#include <iostream>

struct SymbolProperties {
    std::string type;
    std::vector<std::string> param_types;
    std::vector<std::pair<int, int>> occurrences;
};

class SymbolTable {
private:
    std::vector<std::map<std::string, SymbolProperties>> scopes;
    std::map<std::string, SymbolProperties> all_symbols;

public:
    SymbolTable();

    void enter_scope();
    void exit_scope();

    bool declare_symbol(const std::string& name, const std::string& type, int line, int column);
    std::string get_symbol_type(const std::string& name) const;
    void add_occurrence(const std::string& name, int line, int column);

    void set_func_params(const std::string& func_name, const std::vector<std::string>& params);
    std::vector<std::string> get_func_params(const std::string& func_name) const;

    void print_all_symbols() const;
};