#pragma once

#include <string>
#include <memory>
#include <iostream>
#include "../lexical/symbol_table.hpp"
#include "code_generator.hpp"

class ExprNode {
public:
    int line;
    int column;

    ExprNode(int l = 0, int c = 0) : line(l), column(c) {}

    virtual ~ExprNode() = default;
    virtual void print_pre_order() const = 0; 
    virtual std::string evaluate_type(SymbolTable* sym_table) const = 0;
    virtual std::string generate_code(CodeGenerator& cg) const = 0; 
};

class NumberNode : public ExprNode {
public:
    std::string value;

    NumberNode(const std::string& val, int l = 0, int c = 0) : ExprNode(l, c), value(val) {}

    void print_pre_order() const override { std::cout << value << " "; }

    std::string evaluate_type(SymbolTable* /*sym_table*/) const override {
        return value.find('.') != std::string::npos ? "float" : "int";
    }

    std::string generate_code(CodeGenerator&) const override {
        return value; 
    }
};

class IdentNode : public ExprNode {
public:
    std::string name;

    IdentNode(const std::string& id_name, int l = 0, int c = 0) : ExprNode(l, c), name(id_name) {}

    void print_pre_order() const override { std::cout << name << " "; }

    std::string evaluate_type(SymbolTable* sym_table) const override {
        std::string type = sym_table->get_symbol_type(name);
        if (type.empty()) {
            std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << line 
                      << ", Coluna " << column << ": Variavel '" << name << "' nao foi declarada!\n";
            exit(1);
        }
        return type;
    }

    std::string generate_code(CodeGenerator& /*cg*/) const override {
        return name; 
    }
};

class StringNode : public ExprNode {
public:
    std::string text;

    StringNode(const std::string& str, int l = 0, int c = 0) : ExprNode(l, c), text(str) {}

    void print_pre_order() const override { std::cout << text << " "; }

    std::string evaluate_type(SymbolTable* /*sym_table*/) const override {
        return "string";
    }

    std::string generate_code(CodeGenerator& /*cg*/) const override {
        return text; 
    }
};

class FuncCallNode : public ExprNode {
public:
    std::string func_name;
    std::vector<std::string> args;

    FuncCallNode(const std::string& name, std::vector<std::string> a, int l = 0, int c = 0)
        : ExprNode(l, c), func_name(name), args(std::move(a)) {}

    void print_pre_order() const override {
        std::cout << func_name << " ";
        for (const auto& a : args) std::cout << a << " ";
    }

    std::string evaluate_type(SymbolTable* sym_table) const override {
        std::string func_type = sym_table->get_symbol_type(func_name);
        if (func_type != "function") {
            std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << line << ", Coluna " << column 
                      << ": '" << func_name << "' nao e uma funcao declarada!\n";
            exit(1);
        }

        std::vector<std::string> expected_params = sym_table->get_func_params(func_name);

        if (args.size() != expected_params.size()) {
            std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << line << ", Coluna " << column 
                      << ": Chamada da funcao '" << func_name << "' esperava " << expected_params.size() 
                      << " argumentos, mas recebeu " << args.size() << "!\n";
            exit(1);
        }

        for (size_t i = 0; i < args.size(); ++i) {
            std::string arg_type = sym_table->get_symbol_type(args[i]);
            if (arg_type != expected_params[i]) {
                std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << line << ", Coluna " << column 
                          << ": Tipo incompativel no argumento " << i + 1 << " da funcao '" 
                          << func_name << "'. Esperado: '" << expected_params[i] 
                          << "', Recebido: '" << arg_type << "'!\n";
                exit(1);
            }
        }

        return "function";
    }

    std::string generate_code(CodeGenerator& cg) const override {
        std::string call_str = "call " + func_name + ", " + std::to_string(args.size());
        for (const auto& a : args) call_str += ", " + a;
        std::string temp = cg.new_temp();
        cg.emit(temp + " = " + call_str);
        return temp;
    }
};

class BinaryOpNode : public ExprNode {
public:
    std::string op;
    std::unique_ptr<ExprNode> left;
    std::unique_ptr<ExprNode> right;

    BinaryOpNode(std::string oper, std::unique_ptr<ExprNode> l, std::unique_ptr<ExprNode> r)
        : ExprNode(l->line, l->column), op(std::move(oper)), left(std::move(l)), right(std::move(r)) {}

    void print_pre_order() const override {
        std::cout << op << " ";
        if (left) left->print_pre_order();
        if (right) right->print_pre_order();
    }

    std::string evaluate_type(SymbolTable* sym_table) const override {
        std::string type_left = left->evaluate_type(sym_table);
        std::string type_right = right->evaluate_type(sym_table);
        
        if (type_left != type_right) {
            std::cerr << "\n\033[1;34m[ERRO SEMANTICO]\033[0m Linha " << line 
                      << ", Coluna " << column << ": Incompatibilidade de tipos na operacao '" 
                      << op << "'. Esquerda: '" << type_left << "', Direita: '" << type_right << "'!\n";
            exit(1);
        }
        return type_left; 
    }

    std::string generate_code(CodeGenerator& cg) const override {
        std::string left_place = left->generate_code(cg);
        std::string right_place = right->generate_code(cg);
        
        std::string temp = cg.new_temp();
        
        cg.emit(temp + " = " + left_place + " " + op + " " + right_place);
        
        return temp; 
    }
};