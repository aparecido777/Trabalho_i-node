CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
LDFLAGS = -lm

# Arquivos fonte
SOURCES = main.c disk.c inode_mgmt.c directory.c indirect.c permissions.c persistence.c history.c commands.c reports.c utils.c
OBJECTS = $(SOURCES:.c=.o)
EXECUTABLE = inode

# Alvo padrão
all: $(EXECUTABLE)

# Compilar executável
$(EXECUTABLE): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Compilação concluída: $(EXECUTABLE)"

# Compilar arquivos objeto
%.o: %.c inode.h
	$(CC) $(CFLAGS) -c $< -o $@

# Limpar arquivos compilados
clean:
	rm -f $(OBJECTS) $(EXECUTABLE)
	@echo "Limpeza concluída"

# Compilar e executar
run: $(EXECUTABLE)
	./$(EXECUTABLE)

# Compilar com debug
debug: CFLAGS += -DDEBUG
debug: clean $(EXECUTABLE)

# Ajuda
help:
	@echo "Targets disponíveis:"
	@echo "  make all      - Compilar o projeto"
	@echo "  make run      - Compilar e executar"
	@echo "  make clean    - Limpar arquivos compilados"
	@echo "  make debug    - Compilar com debug"
	@echo "  make help     - Mostrar esta mensagem"

.PHONY: all run clean debug help
