#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

/**
 * Cria um novo inode
 */
int create_inode(Disk *disk, InodeType type, const char *permissions) {
    if (!disk || disk->num_inodes >= disk->num_blocks) {
        print_error("Limite de inodes atingido");
        return -1;
    }
    
    int inode_num = disk->num_inodes;
    Inode *inode = &disk->inodes[inode_num];
    
    inode->inode_number = inode_num;
    inode->type = type;
    strncpy(inode->permissions, permissions, 9);
    inode->permissions[9] = '\0';
    inode->created_time = time(NULL);
    inode->size = 0;
    strcpy(inode->username, "root");
    strcpy(inode->groupname, "root");
    inode->link_count = 1;
    inode->symlink_target = NULL;
    
    /* Inicializar ponteiros como não alocados */
    for (int i = 0; i < MAX_POINTERS; i++) {
        inode->pointers[i] = -1;
    }
    
    disk->num_inodes++;
    
    return inode_num;
}

/**
 * Obtém um inode pelo número
 */
Inode* get_inode(Disk *disk, int inode_number) {
    if (!disk || inode_number < 0 || inode_number >= disk->num_inodes) {
        return NULL;
    }
    
    return &disk->inodes[inode_number];
}

/**
 * Deleta um inode e libera seus blocos
 */
void delete_inode(Disk *disk, int inode_number) {
    if (!disk || inode_number < 0 || inode_number >= disk->num_inodes) {
        return;
    }
    
    Inode *inode = get_inode(disk, inode_number);
    if (!inode) return;
    
    /* Liberar blocos alocados */
    for (int i = 0; i < MAX_POINTERS; i++) {
        if (inode->pointers[i] != -1) {
            free_block(disk, inode->pointers[i]);
        }
    }
    
    /* Liberar symlink target se existir */
    if (inode->symlink_target) {
        free(inode->symlink_target);
        inode->symlink_target = NULL;
    }
    
    /* Limpar inode */
    memset(inode, 0, sizeof(Inode));
    inode->inode_number = -1;
}



/**
 * Obtém o tamanho total de um arquivo (incluindo indireção)
 */
int get_file_blocks_count(Inode *inode) {
    if (!inode) return 0;
    
    int count = 0;
    
    /* Contar blocos diretos */
    for (int i = 0; i < 5; i++) {
        if (inode->pointers[i] != -1) {
            count++;
        }
    }
    
    /* Contar blocos indiretos (simplificado) */
    if (inode->pointers[5] != -1) count++;  /* Indireto simples */
    if (inode->pointers[6] != -1) count++;  /* Indireto duplo */
    if (inode->pointers[7] != -1) count++;  /* Indireto triplo */
    
    return count;
}

/**
 * Aumenta o contador de links físicos
 */
void increment_link_count(Inode *inode) {
    if (inode) {
        inode->link_count++;
    }
}

/**
 * Diminui o contador de links físicos
 */
void decrement_link_count(Inode *inode) {
    if (inode && inode->link_count > 0) {
        inode->link_count--;
    }
}
