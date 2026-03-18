#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

/**
 * Estrutura para armazenar usuário atual
 */
typedef struct {
    char username[MAX_USERNAME];
    char groupname[MAX_USERNAME];
    int uid;
    int gid;
} CurrentUser;

/* Usuário atual (padrão: root) */
static CurrentUser current_user = {"root", "root", 0, 0};

/**
 * Define o usuário atual
 */
void set_current_user(const char *username, const char *groupname) {
    if (username) {
        strncpy(current_user.username, username, MAX_USERNAME - 1);
        current_user.username[MAX_USERNAME - 1] = '\0';
    }
    if (groupname) {
        strncpy(current_user.groupname, groupname, MAX_USERNAME - 1);
        current_user.groupname[MAX_USERNAME - 1] = '\0';
    }
}

/**
 * Obtém o usuário atual
 */
void get_current_user(char *username, char *groupname) {
    if (username) {
        strcpy(username, current_user.username);
    }
    if (groupname) {
        strcpy(groupname, current_user.groupname);
    }
}

/**
 * Converte string de permissões para bits
 * Formato: "rwxrwxrwx" (9 caracteres)
 * Retorna: 3 bits (user, group, other)
 */
static int parse_permissions(const char *perm_str) {
    if (!perm_str || strlen(perm_str) < 9) {
        return 0;
    }
    
    int perms = 0;
    
    /* User permissions (bits 6-8) */
    if (perm_str[0] == 'r') perms |= (1 << 8);
    if (perm_str[1] == 'w') perms |= (1 << 7);
    if (perm_str[2] == 'x') perms |= (1 << 6);
    
    /* Group permissions (bits 3-5) */
    if (perm_str[3] == 'r') perms |= (1 << 5);
    if (perm_str[4] == 'w') perms |= (1 << 4);
    if (perm_str[5] == 'x') perms |= (1 << 3);
    
    /* Other permissions (bits 0-2) */
    if (perm_str[6] == 'r') perms |= (1 << 2);
    if (perm_str[7] == 'w') perms |= (1 << 1);
    if (perm_str[8] == 'x') perms |= (1 << 0);
    
    return perms;
}

/**
 * Verifica se o usuário tem permissão para acessar um arquivo
 * action: 'r' (read), 'w' (write), 'x' (execute)
 */
int check_permission(Inode *inode, char action) {
    if (!inode) {
        return 0;
    }
    
    int perms = parse_permissions(inode->permissions);
    int action_bit = 0;
    
    switch (action) {
        case 'r': action_bit = 4; break;  /* Read */
        case 'w': action_bit = 2; break;  /* Write */
        case 'x': action_bit = 1; break;  /* Execute */
        default: return 0;
    }
    
    /* Verificar permissões do usuário */
    if (strcmp(current_user.username, inode->username) == 0) {
        return (perms >> 6) & action_bit;
    }
    
    /* Verificar permissões do grupo */
    if (strcmp(current_user.groupname, inode->groupname) == 0) {
        return (perms >> 3) & action_bit;
    }
    
    /* Verificar permissões de outros */
    return perms & action_bit;
}

/**
 * Verifica se o usuário pode ler um arquivo
 */
int can_read(Inode *inode) {
    return check_permission(inode, 'r');
}

/**
 * Verifica se o usuário pode escrever em um arquivo
 */
int can_write(Inode *inode) {
    return check_permission(inode, 'w');
}

/**
 * Verifica se o usuário pode executar um arquivo
 */
int can_execute(Inode *inode) {
    return check_permission(inode, 'x');
}

/**
 * Altera as permissões de um arquivo
 * Formato: "rwxrwxrwx" ou octal (755, 644, etc)
 */
int change_permissions(Inode *inode, const char *mode_str) {
    if (!inode || !mode_str) {
        return -1;
    }
    
    /* Verificar se é formato octal */
    if (strlen(mode_str) == 3 && mode_str[0] >= '0' && mode_str[0] <= '7') {
        int octal = atoi(mode_str);
        
        char new_perms[10];
        
        /* User */
        new_perms[0] = (octal & 0400) ? 'r' : '-';
        new_perms[1] = (octal & 0200) ? 'w' : '-';
        new_perms[2] = (octal & 0100) ? 'x' : '-';
        
        /* Group */
        new_perms[3] = (octal & 0040) ? 'r' : '-';
        new_perms[4] = (octal & 0020) ? 'w' : '-';
        new_perms[5] = (octal & 0010) ? 'x' : '-';
        
        /* Other */
        new_perms[6] = (octal & 0004) ? 'r' : '-';
        new_perms[7] = (octal & 0002) ? 'w' : '-';
        new_perms[8] = (octal & 0001) ? 'x' : '-';
        new_perms[9] = '\0';
        
        strcpy(inode->permissions, new_perms);
        return 0;
    }
    
    /* Verificar se é formato rwx */
    if (strlen(mode_str) == 9) {
        strcpy(inode->permissions, mode_str);
        return 0;
    }
    
    return -1;
}

/**
 * Imprime as permissões de um arquivo em formato legível
 */
void print_permissions(Inode *inode) {
    if (!inode) {
        return;
    }
    
    printf("Permissões: %s\n", inode->permissions);
    printf("Proprietário: %s\n", inode->username);
    printf("Grupo: %s\n", inode->groupname);
    printf("Links: %d\n", inode->link_count);
}
