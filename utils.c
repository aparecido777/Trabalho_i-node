#include "inode.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/**
 * Imprime mensagem de erro
 */
void print_error(const char *message) {
    if (message) {
        printf("ERRO: %s\n", message);
    }
}

/**
 * Imprime mensagem de sucesso
 */
void print_success(const char *message) {
    if (message) {
        printf("OK: %s\n", message);
    }
}

/**
 * Libera lista de entradas de diretório
 */
void free_directory_entries(DirectoryEntry *entries) {
    DirectoryEntry *current = entries;
    while (current) {
        DirectoryEntry *next = current->next;
        free(current);
        current = next;
    }
}

/**
 * Libera pilha de blocos livres
 */
void free_free_blocks_stack(FreeBlockNode *stack) {
    FreeBlockNode *current = stack;
    while (current) {
        FreeBlockNode *next = current->next;
        free(current);
        current = next;
    }
}

/**
 * Divide uma string em tokens
 */
int split_string(char *str, const char *delim, char **tokens, int max_tokens) {
    if (!str || !delim || !tokens) {
        return 0;
    }
    
    char *copy = (char *)malloc(strlen(str) + 1);
    if (!copy) {
        return 0;
    }
    
    strcpy(copy, str);
    
    int count = 0;
    char *token = strtok(copy, delim);
    
    while (token && count < max_tokens) {
        tokens[count] = (char *)malloc(strlen(token) + 1);
        if (tokens[count]) {
            strcpy(tokens[count], token);
            count++;
        }
        token = strtok(NULL, delim);
    }
    
    free(copy);
    return count;
}

/**
 * Libera tokens
 */
void free_tokens(char **tokens, int count) {
    for (int i = 0; i < count; i++) {
        if (tokens[i]) {
            free(tokens[i]);
        }
    }
}

/**
 * Converte string para inteiro
 */
int string_to_int(const char *str, int *result) {
    if (!str || !result) {
        return 0;
    }
    
    char *endptr;
    long value = strtol(str, &endptr, 10);
    
    if (*endptr != '\0') {
        return 0;
    }
    
    *result = (int)value;
    return 1;
}

/**
 * Verifica se string é um número
 */
int is_number(const char *str) {
    if (!str || *str == '\0') {
        return 0;
    }
    
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
    }
    
    return 1;
}

/**
 * Obtém o tamanho de um arquivo em blocos
 */
int get_file_size_in_blocks(Disk *disk, int inode_number) {
    if (!disk) return 0;
    
    Inode *inode = get_inode(disk, inode_number);
    if (!inode) return 0;
    
    return (inode->size + disk->block_size - 1) / disk->block_size;
}

/**
 * Verifica se um bloco está livre
 */
int is_block_free(Disk *disk, int block_number) {
    if (!disk || block_number < 0 || block_number >= disk->num_blocks) {
        return 0;
    }
    
    return disk->blocks[block_number].type == BLOCK_FREE;
}

/**
 * Conta blocos livres
 */
int count_free_blocks(Disk *disk) {
    if (!disk) return 0;
    
    int count = 0;
    FreeBlockNode *current = disk->free_blocks_stack;
    
    while (current) {
        count++;
        current = current->next;
    }
    
    return count;
}

/**
 * Conta blocos ruins
 */
int count_bad_blocks(Disk *disk) {
    if (!disk) return 0;
    
    int count = 0;
    for (int i = 0; i < disk->num_blocks; i++) {
        if (disk->blocks[i].type == BLOCK_BAD) {
            count++;
        }
    }
    
    return count;
}
