#include "symbol_table.hpp"

SymbolTable::SymbolTable() {
    enter_scope(); 
}

void SymbolTable::enter_scope() {
    scopes.push_back(std::map<std::string, SymbolProperties>());
}

void SymbolTable::exit_scope() {
    if (scopes.size() > 1) { 
        scopes.pop_back();
    }
}

bool SymbolTable::declare_symbol(const std::string& name, const std::string& type, int line, int column) {
    auto& current_scope = scopes.back();

    if (current_scope.find(name) != current_scope.end()) {
        if (current_scope[name].type.empty()) {
            current_scope[name].type = type;
            all_symbols[name].type = type; 
            return true;
        }
        return false; 
    }

    current_scope[name].type = type;
    current_scope[name].occurrences.push_back({line, column});
    
    all_symbols[name].type = type;
    all_symbols[name].occurrences.push_back({line, column});
    
    return true;
}

std::string SymbolTable::get_symbol_type(const std::string& name) const {
    for (int i = scopes.size() - 1; i >= 0; --i) {
        if (scopes[i].find(name) != scopes[i].end()) {
            return scopes[i].at(name).type;
        }
    }
    return ""; 
}

void SymbolTable::add_occurrence(const std::string& name, int line, int column) {
    all_symbols[name].occurrences.push_back({line, column});

    for (int i = scopes.size() - 1; i >= 0; --i) {
        if (scopes[i].find(name) != scopes[i].end()) {
            scopes[i][name].occurrences.push_back({line, column});
            return;
        }
    }
    scopes.back()[name].occurrences.push_back({line, column});
}

void SymbolTable::set_func_params(const std::string& func_name, const std::vector<std::string>& params) {
    if (scopes[0].find(func_name) != scopes[0].end()) {
        scopes[0][func_name].param_types = params;
        all_symbols[func_name].param_types = params; 
    }
}

std::vector<std::string> SymbolTable::get_func_params(const std::string& func_name) const {
    if (scopes[0].find(func_name) != scopes[0].end()) {
        return scopes[0].at(func_name).param_types;
    }
    return {};
}

void SymbolTable::print_all_symbols() const {
    std::cout << "\n=== TABELA DE SIMBOLOS ===\n";
    for (const auto& [name, props] : all_symbols) {
        std::cout << "Identificador: '" << name 
                  << "' | Tipo: '" << (props.type.empty() ? "N/A" : props.type) 
                  << "' | Ocorrencias: ";
        for (const auto& occ : props.occurrences) {
            std::cout << "[L:" << occ.first << ", C:" << occ.second << "] ";
        }
        std::cout << "\n";
    }
    std::cout << "==========================\n";
}