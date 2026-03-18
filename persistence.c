#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define PERSISTENCE_FILE "inode_disk.bin"

/**
 * Salva o disco em arquivo binário
 */
int save_disk(Disk *disk) {
    if (!disk) {
        return -1;
    }
    
    FILE *file = fopen(PERSISTENCE_FILE, "wb");
    if (!file) {
        printf("Erro ao abrir arquivo de persist\u00eancia para escrita\n");
        return -1;
    }
    
    /* Salvar metadados do disco */
    if (fwrite(&disk->num_blocks, sizeof(int), 1, file) != 1) {
        printf("Erro ao salvar n\u00famero de blocos\n");
        fclose(file);
        return -1;
    }
    
    if (fwrite(&disk->block_size, sizeof(int), 1, file) != 1) {
        printf("Erro ao salvar tamanho de bloco\n");
        fclose(file);
        return -1;
    }
    
    /* Salvar blocos */
    for (int i = 0; i < disk->num_blocks; i++) {
        Block *block = &disk->blocks[i];
        
        /* Salvar tipo de bloco */
        if (fwrite(&block->type, sizeof(BlockType), 1, file) != 1) {
            printf("Erro ao salvar tipo de bloco %d\n", i);
            fclose(file);
            return -1;
        }
        
        /* Salvar conte\u00fado do bloco */
        if (block->content) {
            int has_content = 1;
            if (fwrite(&has_content, sizeof(int), 1, file) != 1) {
                printf("Erro ao salvar flag de conte\u00fado\n");
                fclose(file);
                return -1;
            }
            
            if (fwrite(block->content, 1, disk->block_size, file) != (size_t)disk->block_size) {
                printf("Erro ao salvar conte\u00fado do bloco %d\n", i);
                fclose(file);
                return -1;
            }
        } else {
            int has_content = 0;
            if (fwrite(&has_content, sizeof(int), 1, file) != 1) {
                printf("Erro ao salvar flag de conte\u00fado\n");
                fclose(file);
                return -1;
            }
        }
    }
    
    /* Salvar inodes */
    if (fwrite(&disk->num_inodes, sizeof(int), 1, file) != 1) {
        printf("Erro ao salvar número de inodes\n");
        fclose(file);
        return -1;
    }
    
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = &disk->inodes[i];
        
        if (fwrite(inode, sizeof(Inode), 1, file) != 1) {
            printf("Erro ao salvar inode %d\n", i);
            fclose(file);
            return -1;
        }
    }
    
    
    /* Salvar pilha de blocos livres */
    FreeBlockNode *current = disk->free_blocks_stack;
    int count = 0;
    
    /* Contar n\u00famero de blocos livres */
    FreeBlockNode *temp = current;
    while (temp) {
        count++;
        temp = temp->next;
    }
    
    if (fwrite(&count, sizeof(int), 1, file) != 1) {
        printf("Erro ao salvar contagem de blocos livres\n");
        fclose(file);
        return -1;
    }
    
    /* Salvar blocos livres */
    current = disk->free_blocks_stack;
    while (current) {
        if (fwrite(&current->block_number, sizeof(int), 1, file) != 1) {
            printf("Erro ao salvar bloco livre\n");
            fclose(file);
            return -1;
        }
        current = current->next;
    }
    
    fclose(file);
    printf("Disco salvo com sucesso em %s\n", PERSISTENCE_FILE);
    return 0;
}

/**
 * Carrega o disco de arquivo bin\u00e1rio
 */
int load_disk(Disk *disk) {
    if (!disk) {
        return -1;
    }
    
    FILE *file = fopen(PERSISTENCE_FILE, "rb");
    if (!file) {
        printf("Arquivo de persist\u00eancia n\u00e3o encontrado\n");
        return -1;
    }
    
    /* Carregar metadados */
    int num_blocks, block_size;
    
    if (fread(&num_blocks, sizeof(int), 1, file) != 1) {
        printf("Erro ao carregar n\u00famero de blocos\n");
        fclose(file);
        return -1;
    }
    
    if (fread(&block_size, sizeof(int), 1, file) != 1) {
        printf("Erro ao carregar tamanho de bloco\n");
        fclose(file);
        return -1;
    }
    
    /* Verificar compatibilidade */
    if (num_blocks != disk->num_blocks || block_size != disk->block_size) {
        printf("Erro: configura\u00e7\u00e3o de disco incompat\u00edvel\n");
        printf("Esperado: %d blocos x %d bytes\n", disk->num_blocks, disk->block_size);
        printf("Arquivo: %d blocos x %d bytes\n", num_blocks, block_size);
        fclose(file);
        return -1;
    }
    
    /* Carregar blocos */
    for (int i = 0; i < disk->num_blocks; i++) {
        Block *block = &disk->blocks[i];
        
        /* Carregar tipo de bloco */
        if (fread(&block->type, sizeof(BlockType), 1, file) != 1) {
            printf("Erro ao carregar tipo de bloco %d\n", i);
            fclose(file);
            return -1;
        }
        
        /* Carregar conte\u00fado */
        int has_content;
        if (fread(&has_content, sizeof(int), 1, file) != 1) {
            printf("Erro ao carregar flag de conte\u00fado\n");
            fclose(file);
            return -1;
        }
        
        if (has_content) {
            block->content = (char *)malloc(disk->block_size * 10);
            if (!block->content) {
                printf("Erro ao alocar mem\u00f3ria para bloco %d\n", i);
                fclose(file);
                return -1;
            }
            
            if (fread(block->content, 1, disk->block_size, file) != (size_t)disk->block_size) {
                printf("Erro ao carregar conte\u00fado do bloco %d\n", i);
                fclose(file);
                return -1;
            }
        } else {
            block->content = NULL;
        }
    }
    
    
    /* Carregar inodes */
    int num_inodes;
    if (fread(&num_inodes, sizeof(int), 1, file) != 1) {
        printf("Erro ao carregar número de inodes\n");
        fclose(file);
        return -1;
    }
    
    disk->num_inodes = num_inodes;
    
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = &disk->inodes[i];
        
        if (fread(inode, sizeof(Inode), 1, file) != 1) {
            printf("Erro ao carregar inode %d\n", i);
            fclose(file);
            return -1;
        }
    }
    
    /* Carregar pilha de blocos livres */
    int count;
    if (fread(&count, sizeof(int), 1, file) != 1) {
        printf("Erro ao carregar contagem de blocos livres\n");
        fclose(file);
        return -1;
    }
    
    /* Limpar pilha anterior */
    disk->free_blocks_stack = NULL;
    
    /* Carregar blocos livres */
    for (int i = 0; i < count; i++) {
        int block_num;
        if (fread(&block_num, sizeof(int), 1, file) != 1) {
            printf("Erro ao carregar bloco livre\n");
            fclose(file);
            return -1;
        }
        
        FreeBlockNode *node = (FreeBlockNode *)malloc(sizeof(FreeBlockNode));
        if (!node) {
            printf("Erro ao alocar mem\u00f3ria para n\u00f3 de bloco livre\n");
            fclose(file);
            return -1;
        }
        
        node->block_number = block_num;
        node->next = disk->free_blocks_stack;
        disk->free_blocks_stack = node;
    }
    
    fclose(file);
    printf("Disco carregado com sucesso de %s\n", PERSISTENCE_FILE);
    return 0;
}

/**
 * Remove arquivo de persist\u00eancia
 */
int delete_persistence_file() {
    if (remove(PERSISTENCE_FILE) == 0) {
        printf("Arquivo de persist\u00eancia removido\n");
        return 0;
    }
    return -1;
}

/**
 * Verifica se arquivo de persist\u00eancia existe
 */
int persistence_file_exists() {
    FILE *file = fopen(PERSISTENCE_FILE, "rb");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}
