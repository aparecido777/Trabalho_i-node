#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_HISTORY 100
#define MAX_COMMAND_LEN 1024

/**
 * Estrutura para armazenar histórico de comandos
 */
typedef struct {
    char commands[MAX_HISTORY][MAX_COMMAND_LEN];
    int count;
    int current_index;
} CommandHistory;

/* Histórico global */
static CommandHistory history = {
    .count = 0,
    .current_index = -1
};

/**
 * Adiciona comando ao histórico
 */
void add_to_history(const char *command) {
    if (!command || strlen(command) == 0) {
        return;
    }
    
    /* Não adicionar comandos duplicados consecutivos */
    if (history.count > 0 && strcmp(history.commands[history.count - 1], command) == 0) {
        return;
    }
    
    if (history.count < MAX_HISTORY) {
        strncpy(history.commands[history.count], command, MAX_COMMAND_LEN - 1);
        history.commands[history.count][MAX_COMMAND_LEN - 1] = '\0';
        history.count++;
    } else {
        /* Deslocar histórico (remover primeiro comando) */
        for (int i = 0; i < MAX_HISTORY - 1; i++) {
            strcpy(history.commands[i], history.commands[i + 1]);
        }
        strncpy(history.commands[MAX_HISTORY - 1], command, MAX_COMMAND_LEN - 1);
        history.commands[MAX_HISTORY - 1][MAX_COMMAND_LEN - 1] = '\0';
    }
    
    /* Reset índice quando adiciona novo comando */
    history.current_index = -1;
}

/**
 * Obtém comando anterior no histórico
 */
const char* get_previous_command() {
    if (history.count == 0) {
        return NULL;
    }
    
    if (history.current_index == -1) {
        history.current_index = history.count - 1;
    } else if (history.current_index > 0) {
        history.current_index--;
    }
    
    return history.commands[history.current_index];
}

/**
 * Obtém comando seguinte no histórico
 */
const char* get_next_command() {
    if (history.count == 0 || history.current_index == -1) {
        return NULL;
    }
    
    if (history.current_index < history.count - 1) {
        history.current_index++;
        return history.commands[history.current_index];
    } else {
        history.current_index = -1;
        return "";
    }
}

/**
 * Limpa o histórico
 */
void clear_history() {
    history.count = 0;
    history.current_index = -1;
}

/**
 * Imprime o histórico
 */
void print_history() {
    if (history.count == 0) {
        printf("Histórico vazio\n");
        return;
    }
    
    printf("\n=== Histórico de Comandos ===\n");
    for (int i = 0; i < history.count; i++) {
        printf("%3d: %s\n", i + 1, history.commands[i]);
    }
    printf("==============================\n\n");
}

/**
 * Obtém tamanho do histórico
 */
int get_history_size() {
    return history.count;
}

/**
 * Obtém comando pelo índice
 */
const char* get_command_at_index(int index) {
    if (index < 0 || index >= history.count) {
        return NULL;
    }
    return history.commands[index];
}

/**
 * Busca comando no histórico
 */
const char* search_history(const char *pattern) {
    if (!pattern || strlen(pattern) == 0) {
        return NULL;
    }
    
    /* Buscar de trás para frente */
    for (int i = history.count - 1; i >= 0; i--) {
        if (strstr(history.commands[i], pattern) != NULL) {
            return history.commands[i];
        }
    }
    
    return NULL;
}

/**
 * Salva histórico em arquivo
 */
int save_history(const char *filename) {
    if (!filename) {
        return -1;
    }
    
    FILE *file = fopen(filename, "w");
    if (!file) {
        printf("Erro ao abrir arquivo de histórico\n");
        return -1;
    }
    
    for (int i = 0; i < history.count; i++) {
        fprintf(file, "%s\n", history.commands[i]);
    }
    
    fclose(file);
    return 0;
}

/**
 * Carrega histórico de arquivo
 */
int load_history(const char *filename) {
    if (!filename) {
        return -1;
    }
    
    FILE *file = fopen(filename, "r");
    if (!file) {
        return -1;  /* Arquivo não existe, não é erro */
    }
    
    clear_history();
    
    char line[MAX_COMMAND_LEN];
    while (fgets(line, sizeof(line), file) && history.count < MAX_HISTORY) {
        /* Remover newline */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        
        if (strlen(line) > 0) {
            strncpy(history.commands[history.count], line, MAX_COMMAND_LEN - 1);
            history.commands[history.count][MAX_COMMAND_LEN - 1] = '\0';
            history.count++;
        }
    }
    
    fclose(file);
    return 0;
}
