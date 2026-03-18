#include "inode.h"
#include <stdlib.h>
#include <stdio.h>

/**
 * Report 1: Número de blocos ocupados por um arquivo
 */
void report_blocks_per_file(Disk *disk, int inode_number) {
    if (!disk) return;
    
    Inode *inode = get_inode(disk, inode_number);
    if (!inode) {
        print_error("Inode não encontrado");
        return;
    }
    
    int block_count = get_file_blocks_count(inode);
    
    printf("\n=== Report 1: Blocos por Arquivo ===\n");
    printf("Inode: %d\n", inode_number);
    printf("Tipo: %s\n", inode->type == INODE_FILE ? "Arquivo" : "Diretório");
    printf("Tamanho: %d bytes\n", inode->size);
    printf("Blocos ocupados: %d\n", block_count);
    printf("Blocos utilizados: ");
    
    for (int i = 0; i < MAX_POINTERS; i++) {
        if (inode->pointers[i] != -1) {
            printf("%d ", inode->pointers[i]);
        }
    }
    printf("\n=====================================\n\n");
}

/**
 * Report 2: Tamanho do maior arquivo possível
 */
void report_max_file_size(Disk *disk) {
    if (!disk) return;
    
    int block_size = disk->block_size;
    
    /* Alocação direta: 5 blocos */
    int max_direct = 5 * block_size;
    
    /* Indireção simples: 256 ponteiros por bloco (4 bytes cada) */
    int pointers_per_block = block_size / 4;
    int max_simple_indirect = pointers_per_block * block_size;
    
    /* Indireção dupla */
    int max_double_indirect = pointers_per_block * pointers_per_block * block_size;
    
    /* Indireção tripla */
    int max_triple_indirect = pointers_per_block * pointers_per_block * pointers_per_block * block_size;
    
    int total_max = max_direct + max_simple_indirect + max_double_indirect + max_triple_indirect;
    
    printf("\n=== Report 2: Maior Arquivo Possível ===\n");
    printf("Tamanho de bloco: %d bytes\n", block_size);
    printf("Alocação direta (5 blocos): %d bytes\n", max_direct);
    printf("Indireção simples: %d bytes\n", max_simple_indirect);
    printf("Indireção dupla: %d bytes\n", max_double_indirect);
    printf("Indireção tripla: %d bytes\n", max_triple_indirect);
    printf("Total máximo: %d bytes\n", total_max);
    printf("========================================\n\n");
}

/**
 * Report 3: Integridade de arquivos
 */
void report_file_integrity(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 3: Integridade de Arquivos ===\n");
    
    int intact_count = 0;
    int corrupted_count = 0;
    
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = get_inode(disk, i);
        if (!inode || inode->type != INODE_FILE) continue;
        
        int is_corrupted = 0;
        
        /* Verificar se algum bloco é defeituoso */
        for (int j = 0; j < MAX_POINTERS; j++) {
            if (inode->pointers[j] != -1) {
                if (disk->blocks[inode->pointers[j]].type == BLOCK_BAD) {
                    is_corrupted = 1;
                    break;
                }
            }
        }
        
        if (is_corrupted) {
            printf("Inode %d: CORROMPIDO (contém blocos defeituosos)\n", i);
            corrupted_count++;
        } else {
            printf("Inode %d: ÍNTEGRO\n", i);
            intact_count++;
        }
    }
    
    printf("\nTotal íntegros: %d\n", intact_count);
    printf("Total corrompidos: %d\n", corrupted_count);
    printf("=========================================\n\n");
}

/**
 * Report 4: Blocos perdidos
 */
void report_lost_blocks(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 4: Blocos Perdidos ===\n");
    
    int lost_count = 0;
    int lost_bytes = 0;
    
    for (int i = 0; i < disk->num_blocks; i++) {
        if (disk->blocks[i].type != BLOCK_FREE && 
            disk->blocks[i].type != BLOCK_BAD) {
            
            int is_used = 0;
            
            /* Verificar se bloco está sendo usado por algum inode */
            for (int j = 0; j < disk->num_inodes; j++) {
                Inode *inode = get_inode(disk, j);
                if (!inode) continue;
                
                for (int k = 0; k < MAX_POINTERS; k++) {
                    if (inode->pointers[k] == i) {
                        is_used = 1;
                        break;
                    }
                }
                
                if (is_used) break;
            }
            
            if (!is_used) {
                lost_count++;
                lost_bytes += disk->block_size;
            }
        }
    }
    
    printf("Blocos perdidos: %d\n", lost_count);
    printf("Bytes perdidos: %d\n", lost_bytes);
    printf("==================================\n\n");
}

/**
 * Report 5: Visualizar todos os blocos
 */
void report_all_blocks(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 5: Estado de Todos os Blocos ===\n");
    
    for (int i = 0; i < disk->num_blocks; i++) {
        printf("%c", disk->blocks[i].type);
        
        if ((i + 1) % 40 == 0) {
            printf("\n");
        }
    }
    
    if (disk->num_blocks % 40 != 0) {
        printf("\n");
    }
    
    printf("\nLegenda:\n");
    printf("F = Free (Livre)\n");
    printf("B = Bad (Defeituoso)\n");
    printf("I = Inode\n");
    printf("A = Arquivo\n");
    printf("==========================================\n\n");
}

/**
 * Report 6: Visualizar arquivos e diretórios
 */
void report_files_and_dirs(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 6: Arquivos e Diretórios ===\n");
    
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = get_inode(disk, i);
        if (!inode) continue;
        
        const char *type_str;
        if (inode->type == INODE_FILE) {
            type_str = "FILE";
        } else if (inode->type == INODE_DIR) {
            type_str = "DIR";
        } else {
            type_str = "LINK";
        }
        
        int block_count = get_file_blocks_count(inode);
        
        printf("Inode %d: %s - %d bytes - %d blocos\n", 
               i, type_str, inode->size, block_count);
    }
    
    printf("=======================================\n\n");
}

/**
 * Report 7: Árvore de diretórios
 */
void report_directory_tree(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 7: Árvore de Diretórios ===\n");
    printf("/\n");
    
    /* Aqui seria feita a traversal recursiva da árvore de diretórios */
    
    printf("=====================================\n\n");
}

/**
 * Report 8: Links simbólicos e físicos
 */
void report_links(Disk *disk) {
    if (!disk) return;
    
    printf("\n=== Report 8: Links Criados ===\n");
    
    printf("Hard Links:\n");
    int hard_link_count = 0;
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = get_inode(disk, i);
        if (inode && inode->link_count > 1) {
            printf("  Inode %d: %d links\n", i, inode->link_count);
            hard_link_count++;
        }
    }
    
    if (hard_link_count == 0) {
        printf("  Nenhum hard link encontrado\n");
    }
    
    printf("\nSymbolic Links:\n");
    int symlink_count = 0;
    for (int i = 0; i < disk->num_inodes; i++) {
        Inode *inode = get_inode(disk, i);
        if (inode && inode->type == INODE_SYMLINK) {
            printf("  Inode %d: %s\n", i, inode->symlink_target ? inode->symlink_target : "(vazio)");
            symlink_count++;
        }
    }
    
    if (symlink_count == 0) {
        printf("  Nenhum symbolic link encontrado\n");
    }
    
    printf("===============================\n\n");
}
