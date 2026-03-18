#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/**
 * Estrutura para armazenar ponteiros indiretos
 * Cada bloco indireto pode conter múltiplos ponteiros para outros blocos
 */
typedef struct {
    int pointers[MAX_INDIRECT_POINTERS];
} IndirectBlock;

/* Tabela global de blocos indiretos */
static IndirectBlock *indirect_blocks[1000] = {NULL};

/**
 * Aloca um bloco indireto e retorna seu número
 */
static int allocate_indirect_block(Disk *disk) {
    int block_num = allocate_block(disk);
    if (block_num == -1) {
        return -1;
    }
    
    if (!indirect_blocks[block_num]) {
        indirect_blocks[block_num] = (IndirectBlock *)malloc(sizeof(IndirectBlock));
        if (!indirect_blocks[block_num]) {
            free_block(disk, block_num);
            return -1;
        }
        memset(indirect_blocks[block_num]->pointers, -1, sizeof(indirect_blocks[block_num]->pointers));
    }
    
    return block_num;
}

/**
 * Aloca blocos para um arquivo com suporte a indireção
 * Retorna o número de blocos alocados
 */
int allocate_file_blocks(Disk *disk, Inode *inode, int size) {
    if (!disk || !inode || size <= 0) {
        return -1;
    }
    
    int blocks_needed = (size + disk->block_size - 1) / disk->block_size;
    int blocks_allocated = 0;
    
    /* Alocação direta (5 blocos) */
    for (int i = 0; i < 5 && blocks_allocated < blocks_needed; i++) {
        int block_num = allocate_block(disk);
        if (block_num == -1) {
            return blocks_allocated;  /* Disco cheio */
        }
        inode->pointers[i] = block_num;
        blocks_allocated++;
    }
    
    if (blocks_allocated >= blocks_needed) {
        return blocks_allocated;
    }
    
    /* Indireção simples (ponteiro 5) */
    int indirect_simple = allocate_indirect_block(disk);
    if (indirect_simple == -1) {
        return blocks_allocated;
    }
    
    inode->pointers[5] = indirect_simple;
    IndirectBlock *ib_simple = indirect_blocks[indirect_simple];
    
    for (int i = 0; i < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; i++) {
        int block_num = allocate_block(disk);
        if (block_num == -1) {
            return blocks_allocated;
        }
        ib_simple->pointers[i] = block_num;
        blocks_allocated++;
    }
    
    if (blocks_allocated >= blocks_needed) {
        return blocks_allocated;
    }
    
    /* Indireção dupla (ponteiro 6) */
    int indirect_double = allocate_indirect_block(disk);
    if (indirect_double == -1) {
        return blocks_allocated;
    }
    
    inode->pointers[6] = indirect_double;
    IndirectBlock *ib_double = indirect_blocks[indirect_double];
    
    for (int i = 0; i < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; i++) {
        int indirect_level2 = allocate_indirect_block(disk);
        if (indirect_level2 == -1) {
            return blocks_allocated;
        }
        
        ib_double->pointers[i] = indirect_level2;
        IndirectBlock *ib_level2 = indirect_blocks[indirect_level2];
        
        for (int j = 0; j < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; j++) {
            int block_num = allocate_block(disk);
            if (block_num == -1) {
                return blocks_allocated;
            }
            ib_level2->pointers[j] = block_num;
            blocks_allocated++;
        }
    }
    
    if (blocks_allocated >= blocks_needed) {
        return blocks_allocated;
    }
    
    /* Indireção tripla (ponteiro 7) */
    int indirect_triple = allocate_indirect_block(disk);
    if (indirect_triple == -1) {
        return blocks_allocated;
    }
    
    inode->pointers[7] = indirect_triple;
    IndirectBlock *ib_triple = indirect_blocks[indirect_triple];
    
    for (int i = 0; i < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; i++) {
        int indirect_level2 = allocate_indirect_block(disk);
        if (indirect_level2 == -1) {
            return blocks_allocated;
        }
        
        ib_triple->pointers[i] = indirect_level2;
        IndirectBlock *ib_level2 = indirect_blocks[indirect_level2];
        
        for (int j = 0; j < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; j++) {
            int indirect_level3 = allocate_indirect_block(disk);
            if (indirect_level3 == -1) {
                return blocks_allocated;
            }
            
            ib_level2->pointers[j] = indirect_level3;
            IndirectBlock *ib_level3 = indirect_blocks[indirect_level3];
            
            for (int k = 0; k < MAX_INDIRECT_POINTERS && blocks_allocated < blocks_needed; k++) {
                int block_num = allocate_block(disk);
                if (block_num == -1) {
                    return blocks_allocated;
                }
                ib_level3->pointers[k] = block_num;
                blocks_allocated++;
            }
        }
    }
    
    return blocks_allocated;
}

/**
 * Libera blocos de um arquivo (incluindo indireção)
 */
void free_file_blocks(Disk *disk, Inode *inode) {
    if (!disk || !inode) {
        return;
    }
    
    /* Liberar blocos diretos */
    for (int i = 0; i < 5; i++) {
        if (inode->pointers[i] != -1) {
            free_block(disk, inode->pointers[i]);
            inode->pointers[i] = -1;
        }
    }
    
    /* Liberar indireção simples */
    if (inode->pointers[5] != -1) {
        IndirectBlock *ib_simple = indirect_blocks[inode->pointers[5]];
        if (ib_simple) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib_simple->pointers[i] != -1) {
                    free_block(disk, ib_simple->pointers[i]);
                }
            }
            free(ib_simple);
            indirect_blocks[inode->pointers[5]] = NULL;
        }
        free_block(disk, inode->pointers[5]);
        inode->pointers[5] = -1;
    }
    
    /* Liberar indireção dupla */
    if (inode->pointers[6] != -1) {
        IndirectBlock *ib_double = indirect_blocks[inode->pointers[6]];
        if (ib_double) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib_double->pointers[i] != -1) {
                    IndirectBlock *ib_level2 = indirect_blocks[ib_double->pointers[i]];
                    if (ib_level2) {
                        for (int j = 0; j < MAX_INDIRECT_POINTERS; j++) {
                            if (ib_level2->pointers[j] != -1) {
                                free_block(disk, ib_level2->pointers[j]);
                            }
                        }
                        free(ib_level2);
                        indirect_blocks[ib_double->pointers[i]] = NULL;
                    }
                    free_block(disk, ib_double->pointers[i]);
                }
            }
            free(ib_double);
            indirect_blocks[inode->pointers[6]] = NULL;
        }
        free_block(disk, inode->pointers[6]);
        inode->pointers[6] = -1;
    }
    
    /* Liberar indireção tripla */
    if (inode->pointers[7] != -1) {
        IndirectBlock *ib_triple = indirect_blocks[inode->pointers[7]];
        if (ib_triple) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib_triple->pointers[i] != -1) {
                    IndirectBlock *ib_level2 = indirect_blocks[ib_triple->pointers[i]];
                    if (ib_level2) {
                        for (int j = 0; j < MAX_INDIRECT_POINTERS; j++) {
                            if (ib_level2->pointers[j] != -1) {
                                IndirectBlock *ib_level3 = indirect_blocks[ib_level2->pointers[j]];
                                if (ib_level3) {
                                    for (int k = 0; k < MAX_INDIRECT_POINTERS; k++) {
                                        if (ib_level3->pointers[k] != -1) {
                                            free_block(disk, ib_level3->pointers[k]);
                                        }
                                    }
                                    free(ib_level3);
                                    indirect_blocks[ib_level2->pointers[j]] = NULL;
                                }
                                free_block(disk, ib_level2->pointers[j]);
                            }
                        }
                        free(ib_level2);
                        indirect_blocks[ib_triple->pointers[i]] = NULL;
                    }
                    free_block(disk, ib_triple->pointers[i]);
                }
            }
            free(ib_triple);
            indirect_blocks[inode->pointers[7]] = NULL;
        }
        free_block(disk, inode->pointers[7]);
        inode->pointers[7] = -1;
    }
}

/**
 * Obtém o número total de blocos ocupados por um arquivo
 */
int get_total_file_blocks(Inode *inode) {
    if (!inode) {
        return 0;
    }
    
    int total = 0;
    
    /* Contar blocos diretos */
    for (int i = 0; i < 5; i++) {
        if (inode->pointers[i] != -1) {
            total++;
        }
    }
    
    /* Contar indireção simples */
    if (inode->pointers[5] != -1) {
        total++;  /* Bloco indireto */
        IndirectBlock *ib = indirect_blocks[inode->pointers[5]];
        if (ib) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib->pointers[i] != -1) {
                    total++;
                }
            }
        }
    }
    
    /* Contar indireção dupla */
    if (inode->pointers[6] != -1) {
        total++;  /* Bloco indireto duplo */
        IndirectBlock *ib_double = indirect_blocks[inode->pointers[6]];
        if (ib_double) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib_double->pointers[i] != -1) {
                    total++;  /* Bloco indireto nível 2 */
                    IndirectBlock *ib_level2 = indirect_blocks[ib_double->pointers[i]];
                    if (ib_level2) {
                        for (int j = 0; j < MAX_INDIRECT_POINTERS; j++) {
                            if (ib_level2->pointers[j] != -1) {
                                total++;
                            }
                        }
                    }
                }
            }
        }
    }
    
    /* Contar indireção tripla */
    if (inode->pointers[7] != -1) {
        total++;  /* Bloco indireto triplo */
        IndirectBlock *ib_triple = indirect_blocks[inode->pointers[7]];
        if (ib_triple) {
            for (int i = 0; i < MAX_INDIRECT_POINTERS; i++) {
                if (ib_triple->pointers[i] != -1) {
                    total++;  /* Bloco indireto nível 2 */
                    IndirectBlock *ib_level2 = indirect_blocks[ib_triple->pointers[i]];
                    if (ib_level2) {
                        for (int j = 0; j < MAX_INDIRECT_POINTERS; j++) {
                            if (ib_level2->pointers[j] != -1) {
                                total++;  /* Bloco indireto nível 3 */
                                IndirectBlock *ib_level3 = indirect_blocks[ib_level2->pointers[j]];
                                if (ib_level3) {
                                    for (int k = 0; k < MAX_INDIRECT_POINTERS; k++) {
                                        if (ib_level3->pointers[k] != -1) {
                                            total++;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    return total;
}
