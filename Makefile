# Compilador e flags
CXX = g++
OPTFLAGS = -O2
CXXFLAGS = -std=c++17 $(OPTFLAGS) -Wall -Wextra -Iinclude

# Nome do executável
TARGET = convcc

# Diretório de build e testes
BUILD_DIR = build
TESTS_DIR = tests

# Lista de arquivos fonte
SRCS = main.cpp \
       lexical/symbol_table.cpp \
       lexical/lexer.cpp \
       syntactic/LL1_utils.cpp \
       syntactic/parser.cpp

# Transforma a lista de .cpp em caminhos de .o dentro da pasta build/
OBJS = $(patsubst %.cpp, $(BUILD_DIR)/%.o, $(SRCS))

# Descobre todos os testes existentes na pasta tests/
ALL_TESTS = $(patsubst $(TESTS_DIR)/%.txt, %, $(wildcard $(TESTS_DIR)/*.txt))

all: $(TARGET)

# Linkagem do executável
$(TARGET): $(OBJS)
	@echo "Construindo o executavel $(TARGET)..."
	$(CXX) $(CXXFLAGS) -o $@ $^
	@echo "Build concluido! Para testar, rode: ./$(TARGET) $(TESTS_DIR)/programa_correto_1.txt"

# Compilação dos objetos
$(BUILD_DIR)/%.o: %.cpp
	@echo "Compilando $<..."
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Atalhos para os programas de teste do projeto
programa_1: $(TARGET)
	./$(TARGET) $(TESTS_DIR)/programa_1.txt

programa_2: $(TARGET)
	./$(TARGET) $(TESTS_DIR)/programa_2.txt

programa_3: $(TARGET)
	./$(TARGET) $(TESTS_DIR)/programa_3.txt

# Roda todos os testes encontrados em tests/
run-tests: $(TARGET)
	@for t in $(ALL_TESTS); do \
		./$(TARGET) $(TESTS_DIR)/$$t.txt; \
		echo ""; \
	done

# Atalho dinâmico: make <nome-do-teste> roda tests/<nome-do-teste>.txt
%: $(TARGET)
	@if [ -f "$(TESTS_DIR)/$@.txt" ]; then \
		./$(TARGET) $(TESTS_DIR)/$@.txt; \
	fi

# Limpeza
clean:
	@echo "Limpando arquivos compilados..."
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all clean programa_1 programa_2 programa_3 run-tests