#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Tabela global de blocos de diretório */
static DirectoryBlock *dir_blocks[1000] = {NULL};

/**
 * Adiciona uma entrada a um diretório
 */
int add_directory_entry(Disk *disk, int dir_inode, const char *name, 
                        int target_inode, InodeType type) {
    if (!disk || !name) {
        return -1;
    }
    
    Inode *dir = get_inode(disk, dir_inode);
    if (!dir || dir->type != INODE_DIR) {
        print_error("Nao eh um diretorio");
        return -1;
    }
    
    /* Verificar se arquivo já existe */
    if (find_inode_by_name(disk, dir_inode, name) != -1) {
        print_error("Arquivo/diretorio ja existe");
        return -1;
    }
    
    /* Obter ou criar bloco de diretório */
    int block_num = dir->pointers[0];
    if (block_num == -1) {
        block_num = allocate_block(disk);
        if (block_num == -1) {
            print_error("Disco cheio");
            return -1;
        }
        dir->pointers[0] = block_num;
    }
    
    /* Inicializar bloco de diretório se necessário */
    if (!dir_blocks[block_num]) {
        dir_blocks[block_num] = (DirectoryBlock *)malloc(sizeof(DirectoryBlock));
        if (!dir_blocks[block_num]) {
            print_error("Erro ao alocar memoria");
            return -1;
        }
        dir_blocks[block_num]->count = 0;
    }
    
    DirectoryBlock *db = dir_blocks[block_num];
    
    /* Verificar se há espaço */
    if (db->count >= MAX_DIR_ENTRIES) {
        print_error("Diretorio cheio");
        return -1;
    }
    
    /* Adicionar entrada */
    char entry[MAX_FILENAME + 10];
    snprintf(entry, sizeof(entry), "%s:%d:%d", name, target_inode, (int)type);
    strcpy(db->entries[db->count], entry);
    db->count++;
    
    return 0;
}

/**
 * Remove uma entrada de um diretório
 */
int remove_directory_entry(Disk *disk, int dir_inode, const char *name) {
    if (!disk || !name) {
        return -1;
    }
    
    Inode *dir = get_inode(disk, dir_inode);
    if (!dir || dir->type != INODE_DIR) {
        print_error("Nao eh um diretorio");
        return -1;
    }
    
    int block_num = dir->pointers[0];
    if (block_num == -1 || !dir_blocks[block_num]) {
        print_error("Entrada nao encontrada");
        return -1;
    }
    
    DirectoryBlock *db = dir_blocks[block_num];
    
    /* Procurar e remover entrada */
    for (int i = 0; i < db->count; i++) {
        char entry_name[MAX_FILENAME];
        sscanf(db->entries[i], "%[^:]", entry_name);
        
        if (strcmp(entry_name, name) == 0) {
            /* Remover (deslocar entradas posteriores) */
            for (int j = i; j < db->count - 1; j++) {
                strcpy(db->entries[j], db->entries[j + 1]);
            }
            db->count--;
            return 0;
        }
    }
    
    print_error("Entrada nao encontrada");
    return -1;
}

/**
 * Encontra um inode pelo nome em um diretório
 */
int find_inode_by_name(Disk *disk, int dir_inode, const char *name) {
    if (!disk || !name) {
        return -1;
    }
    
    Inode *dir = get_inode(disk, dir_inode);
    if (!dir || dir->type != INODE_DIR) {
        return -1;
    }
    
    int block_num = dir->pointers[0];
    if (block_num == -1 || !dir_blocks[block_num]) {
        return -1;
    }
    
    DirectoryBlock *db = dir_blocks[block_num];
    
    
    /* Procurar entrada */
    for (int i = 0; i < db->count; i++) {
        char entry_name[MAX_FILENAME];
        int inode_num;
        int type;
        
        sscanf(db->entries[i], "%[^:]:%d:%d", entry_name, &inode_num, &type);
        
        if (strcmp(entry_name, name) == 0) {
            return inode_num;
        }
    }
    
    return -1;
}

/**
 * Obtém entradas de diretório
 */
DirectoryEntry* get_directory_entries(Disk *disk, int dir_inode) {
    if (!disk) return NULL;
    
    Inode *inode = get_inode(disk, dir_inode);
    if (!inode || inode->type != INODE_DIR) {
        return NULL;
    }
    
    int block_num = inode->pointers[0];
    if (block_num == -1 || !dir_blocks[block_num]) {
        return NULL;
    }
    
    DirectoryBlock *db = dir_blocks[block_num];
    DirectoryEntry *head = NULL;
    DirectoryEntry *tail = NULL;
    
    /* Converter entradas */
    for (int i = 0; i < db->count; i++) {
        char entry_name[MAX_FILENAME];
        int inode_num;
        int type;
        
        sscanf(db->entries[i], "%[^:]:%d:%d", entry_name, &inode_num, &type);
        
        DirectoryEntry *new_entry = (DirectoryEntry *)malloc(sizeof(DirectoryEntry));
        if (!new_entry) continue;
        
        strcpy(new_entry->name, entry_name);
        new_entry->inode_number = inode_num;
        new_entry->type = (InodeType)type;
        new_entry->next = NULL;
        
        if (!head) {
            head = new_entry;
            tail = new_entry;
        } else {
            tail->next = new_entry;
            tail = new_entry;
        }
    }
    
    return head;
}

/**
 * Verifica se um diretório está vazio
 */
int is_directory_empty(Disk *disk, int dir_inode) {
    if (!disk) return 1;
    
    Inode *dir = get_inode(disk, dir_inode);
    if (!dir || dir->type != INODE_DIR) {
        return 1;
    }
    
    DirectoryEntry *entries = get_directory_entries(disk, dir_inode);
    
    /* Contar entradas que não são . ou .. */
    int count = 0;
    DirectoryEntry *current = entries;
    
    while (current) {
        if (strcmp(current->name, ".") != 0 && strcmp(current->name, "..") != 0) {
            count++;
        }
        current = current->next;
    }
    
    free_directory_entries(entries);
    
    return count == 0;
}

/**
 * Lista entradas de um diretório
 */
void list_directory(Disk *disk, int dir_inode, int long_format) {
    if (!disk) return;
    
    Inode *dir = get_inode(disk, dir_inode);
    if (!dir || dir->type != INODE_DIR) {
        print_error("Nao eh um diretorio");
        return;
    }
    
    DirectoryEntry *entries = get_directory_entries(disk, dir_inode);
    
    printf("\nListagem do diretorio:\n");
    printf("=====================\n");
    
    if (long_format) {
        printf("%-10s %-10s %-10s %s\n", "Tipo", "Inode", "Tamanho", "Nome");
        printf("%-10s %-10s %-10s %s\n", "----", "-----", "------", "----");
    }
    
    if (!entries) {
        printf("(vazio)\n");
    } else {
        DirectoryEntry *current = entries;
        while (current) {
            const char *type_str = (current->type == INODE_FILE) ? "FILE" :
                                  (current->type == INODE_DIR) ? "DIR" : "LINK";
            
            if (long_format) {
                Inode *inode = get_inode(disk, current->inode_number);
                int size = inode ? inode->size : 0;
                printf("%-10s %-10d %-10d %s\n", type_str, current->inode_number, size, current->name);
            } else {
                printf("%s  ", current->name);
            }
            
            current = current->next;
        }
        
        if (!long_format) {
            printf("\n");
        } else {
            printf("\n");
        }
    }
    
    printf("=====================\n\n");
    
    free_directory_entries(entries);
}

/**
 * Obtém acesso à tabela de blocos de diretório (para persistência)
 */
DirectoryBlock** get_dir_blocks() {
    return dir_blocks;
}

/**
 * Define um bloco de diretório (para carregamento)
 */
void set_dir_block(int block_num, DirectoryBlock *block) {
    if (block_num >= 0 && block_num < 1000) {
        if (dir_blocks[block_num]) {
            free(dir_blocks[block_num]);
        }
        dir_blocks[block_num] = block;
    }
}
