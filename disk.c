#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/**
 * Inicializa um novo disco
 */
Disk* disk_init(int num_blocks, int block_size) {
    Disk *disk = (Disk *)malloc(sizeof(Disk));
    if (!disk) {
        print_error("Erro ao alocar memória para disco");
        return NULL;
    }
    
    disk->num_blocks = num_blocks;
    disk->block_size = block_size;
    
    /* Alocar vetor de blocos */
    disk->blocks = (Block *)malloc(num_blocks * sizeof(Block));
    if (!disk->blocks) {
        print_error("Erro ao alocar memória para blocos");
        free(disk);
        return NULL;
    }
    
    /* Inicializar blocos como livres */
    for (int i = 0; i < num_blocks; i++) {
        disk->blocks[i].block_number = i;
        disk->blocks[i].type = BLOCK_FREE;
        disk->blocks[i].content = (char *)malloc(block_size);
        memset(disk->blocks[i].content, 0, block_size);
    }
    
    /* Alocar vetor de inodes (máximo 1 inode por bloco) */
    disk->inodes = (Inode *)malloc(num_blocks * sizeof(Inode));
    if (!disk->inodes) {
        print_error("Erro ao alocar memória para inodes");
        free(disk->blocks);
        free(disk);
        return NULL;
    }
    
    disk->num_inodes = 0;
    
    /* Criar pilha de blocos livres (em ordem reversa) */
    disk->free_blocks_stack = NULL;
    for (int i = num_blocks - 1; i >= 0; i--) {
        FreeBlockNode *node = (FreeBlockNode *)malloc(sizeof(FreeBlockNode));
        if (!node) {
            print_error("Erro ao alocar nó da pilha");
            disk_free(disk);
            return NULL;
        }
        node->block_number = i;
        node->next = disk->free_blocks_stack;
        disk->free_blocks_stack = node;
    }
    
    /* Criar inode raiz (/) */
    int root_inode_num = create_inode(disk, INODE_DIR, "drwxr-xr-x");
    if (root_inode_num == -1) {
        print_error("Erro ao criar inode raiz");
        disk_free(disk);
        return NULL;
    }
    
    /* Alocar bloco para raiz */
    int root_block = allocate_block(disk);
    if (root_block == -1) {
        print_error("Erro ao alocar bloco para raiz");
        disk_free(disk);
        return NULL;
    }
    
    Inode *root = get_inode(disk, root_inode_num);
    if (root) {
        root->pointers[0] = root_block;
        disk->blocks[root_block].type = BLOCK_INODE;
    }
    
    print_success("Disco inicializado com sucesso");
    printf("  Blocos: %d\n", num_blocks);
    printf("  Tamanho de bloco: %d bytes\n", block_size);
    printf("  Tamanho total: %d bytes\n", num_blocks * block_size);
    
    return disk;
}

/**
 * Libera memória do disco
 */
void disk_free(Disk *disk) {
    if (!disk) return;
    
    /* Liberar blocos */
    if (disk->blocks) {
        for (int i = 0; i < disk->num_blocks; i++) {
            if (disk->blocks[i].content) {
                free(disk->blocks[i].content);
            }
        }
        free(disk->blocks);
    }
    
    /* Liberar inodes */
    if (disk->inodes) {
        for (int i = 0; i < disk->num_inodes; i++) {
            if (disk->inodes[i].symlink_target) {
                free(disk->inodes[i].symlink_target);
            }
        }
        free(disk->inodes);
    }
    
    /* Liberar pilha de blocos livres */
    free_free_blocks_stack(disk->free_blocks_stack);
    
    free(disk);
}

/**
 * Aloca um bloco livre do disco
 */
int allocate_block(Disk *disk) {
    if (!disk || !disk->free_blocks_stack) {
        print_error("Sem blocos livres disponíveis");
        return -1;
    }
    
    /* Pop da pilha */
    FreeBlockNode *node = disk->free_blocks_stack;
    int block_number = node->block_number;
    disk->free_blocks_stack = node->next;
    free(node);
    
    /* Marcar bloco como alocado */
    disk->blocks[block_number].type = BLOCK_FILE;
    
    return block_number;
}

/**
 * Libera um bloco de volta para a pilha
 */
void free_block(Disk *disk, int block_number) {
    if (!disk || block_number < 0 || block_number >= disk->num_blocks) {
        print_error("Número de bloco inválido");
        return;
    }
    
    /* Limpar conteúdo do bloco */
    disk->blocks[block_number].type = BLOCK_FREE;
    memset(disk->blocks[block_number].content, 0, disk->block_size);
    
    /* Push na pilha */
    FreeBlockNode *node = (FreeBlockNode *)malloc(sizeof(FreeBlockNode));
    if (!node) {
        print_error("Erro ao alocar nó da pilha");
        return;
    }
    
    node->block_number = block_number;
    node->next = disk->free_blocks_stack;
    disk->free_blocks_stack = node;
}

/**
 * Marca um bloco como defeituoso
 */
void mark_block_bad(Disk *disk, int block_number) {
    if (!disk || block_number < 0 || block_number >= disk->num_blocks) {
        print_error("Número de bloco inválido");
        return;
    }
    
    /* Se estava na pilha de livres, remover */
    if (disk->blocks[block_number].type == BLOCK_FREE) {
        FreeBlockNode *current = disk->free_blocks_stack;
        FreeBlockNode *prev = NULL;
        
        while (current) {
            if (current->block_number == block_number) {
                if (prev) {
                    prev->next = current->next;
                } else {
                    disk->free_blocks_stack = current->next;
                }
                free(current);
                break;
            }
            prev = current;
            current = current->next;
        }
    }
    
    disk->blocks[block_number].type = BLOCK_BAD;
    print_success("Bloco marcado como defeituoso");
}

/**
 * Retorna informações do disco
 */
void disk_info(Disk *disk) {
    if (!disk) return;
    
    int free_blocks = 0;
    FreeBlockNode *current = disk->free_blocks_stack;
    while (current) {
        free_blocks++;
        current = current->next;
    }
    
    int used_blocks = disk->num_blocks - free_blocks;
    int bad_blocks = 0;
    
    for (int i = 0; i < disk->num_blocks; i++) {
        if (disk->blocks[i].type == BLOCK_BAD) {
            bad_blocks++;
        }
    }
    
    printf("\n=== Informações do Disco ===\n");
    printf("Blocos totais:    %d\n", disk->num_blocks);
    printf("Blocos livres:    %d\n", free_blocks);
    printf("Blocos usados:    %d\n", used_blocks);
    printf("Blocos ruins:     %d\n", bad_blocks);
    printf("Tamanho de bloco: %d bytes\n", disk->block_size);
    printf("Tamanho total:    %d bytes\n", disk->num_blocks * disk->block_size);
    printf("Espaço livre:     %d bytes\n", free_blocks * disk->block_size);
    printf("Espaço usado:     %d bytes\n", used_blocks * disk->block_size);
    printf("============================\n\n");
}
