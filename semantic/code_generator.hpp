#pragma once

#include <string>
#include <vector>
#include <iostream>

class CodeGenerator {
private:
    int temp_count = 0;
    int label_count = 0;
    std::vector<std::string> instructions;
    bool capturing = false;
    std::vector<std::string> capture_buffer;

public:
    // Redireciona emit() para um buffer em vez da lista final de instrucoes
    void begin_capture() {
        capturing = true;
        capture_buffer.clear();
    }

    // Encerra a captura e retorna o buffer acumulado
    std::vector<std::string> end_capture() {
        capturing = false;
        return capture_buffer;
    }

    // Anexa um bloco de instrucoes ja capturado na lista final
    void emit_all(const std::vector<std::string>& insts) {
        for (const auto& inst : insts) instructions.push_back(inst);
    }

    // Gera uma nova variável temporária
    std::string new_temp() {
        return "t" + std::to_string(temp_count++);
    }

    // Gera um novo rótulo para desvios
    std::string new_label() {
        return "L" + std::to_string(label_count++);
    }

    // Guarda uma instrução gerada
    void emit(const std::string& instruction) {
        if (capturing) {
            capture_buffer.push_back(instruction);
        } else {
            instructions.push_back(instruction);
        }
    }

    // Imprime todo o código intermediário gerado no final
    void print_code() const {
        std::cout << "\n--- CODIGO INTERMEDIARIO GERADO ---\n";
        for (const auto& inst : instructions) {
            std::cout << inst << "\n";
        }
        std::cout << "-----------------------------------------\n";
    }
};