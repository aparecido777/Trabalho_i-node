#include "inode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/**
 * touch <nome> <tamanho> - Criar arquivo
 */
int cmd_touch(ExecutionContext *ctx, const char *name, int size) {
    if (!ctx || !ctx->disk || !name || size < 0) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    /* Verificar se arquivo já existe */
    if (find_inode_by_name(ctx->disk, ctx->current_dir_inode, name) != -1) {
        print_error("Arquivo já existe");
        return -1;
    }
    
    /* Criar novo inode de arquivo */
    int inode_num = create_inode(ctx->disk, INODE_FILE, "-rw-r--r--");
    if (inode_num == -1) {
        print_error("Erro ao criar inode");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode) {
        return -1;
    }
    
    inode->size = size;
    
    /* Alocar blocos com suporte a indireção */
    int blocks_allocated = allocate_file_blocks(ctx->disk, inode, size);
    if (blocks_allocated <= 0) {
        print_error("Disco cheio");
        delete_inode(ctx->disk, inode_num);
        return -1;
    }
    
    /* Adicionar entrada ao diretório */
    if (add_directory_entry(ctx->disk, ctx->current_dir_inode, name, inode_num, INODE_FILE) != 0) {
        print_error("Erro ao adicionar entrada ao diretório");
        delete_inode(ctx->disk, inode_num);
        return -1;
    }
    
    printf("Arquivo criado: %s (%d bytes)\n", name, size);
    return 0;
}

/**
 * mkdir <nome> - Criar diretório
 */
int cmd_mkdir(ExecutionContext *ctx, const char *name) {
    if (!ctx || !ctx->disk || !name) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    /* Verificar se diretório já existe */
    if (find_inode_by_name(ctx->disk, ctx->current_dir_inode, name) != -1) {
        print_error("Diretório já existe");
        return -1;
    }
    
    /* Criar novo inode de diretório */
    int inode_num = create_inode(ctx->disk, INODE_DIR, "drwxr-xr-x");
    if (inode_num == -1) {
        print_error("Erro ao criar inode");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode) {
        return -1;
    }
    
    /* Alocar bloco para diretório */
    int block_num = allocate_block(ctx->disk);
    if (block_num == -1) {
        print_error("Disco cheio");
        delete_inode(ctx->disk, inode_num);
        return -1;
    }
    
    inode->pointers[0] = block_num;
    
    /* Adicionar entradas . e .. */
    add_directory_entry(ctx->disk, inode_num, ".", inode_num, INODE_DIR);
    add_directory_entry(ctx->disk, inode_num, "..", ctx->current_dir_inode, INODE_DIR);
    
    /* Adicionar entrada ao diretório pai */
    if (add_directory_entry(ctx->disk, ctx->current_dir_inode, name, inode_num, INODE_DIR) != 0) {
        print_error("Erro ao adicionar entrada ao diretório");
        delete_inode(ctx->disk, inode_num);
        return -1;
    }
    
    printf("Diretório criado: %s\n", name);
    return 0;
}

/**
 * cd <nome> ou .. ou / - Navegar
 */
int cmd_cd(ExecutionContext *ctx, const char *path) {
    if (!ctx || !ctx->disk || !path) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    if (strcmp(path, "/") == 0) {
        /* Ir para raiz */
        ctx->current_dir_inode = 0;
        printf("Diretório atual: /\n");
        return 0;
    }
    
    if (strcmp(path, "..") == 0) {
        /* Ir para diretório pai */
        int parent_inode = find_inode_by_name(ctx->disk, ctx->current_dir_inode, "..");
        if (parent_inode == -1) {
            print_error("Diretório pai não encontrado");
            return -1;
        }
        ctx->current_dir_inode = parent_inode;
        printf("Diretório atual: ..\n");
        return 0;
    }
    
    /* Buscar diretório */
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, path);
    if (inode_num == -1) {
        print_error("Diretório não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode || inode->type != INODE_DIR) {
        print_error("Não é um diretório");
        return -1;
    }
    
    ctx->current_dir_inode = inode_num;
    printf("Diretório atual: %s\n", path);
    return 0;
}

/**
 * ls ou ls -l - Listar arquivos
 */
int cmd_ls(ExecutionContext *ctx, int long_format) {
    if (!ctx || !ctx->disk) {
        print_error("Contexto inválido");
        return -1;
    }
    
    list_directory(ctx->disk, ctx->current_dir_inode, long_format);
    return 0;
}

/**
 * rm <nome> - Deletar arquivo
 */
int cmd_rm(ExecutionContext *ctx, const char *name) {
    if (!ctx || !ctx->disk || !name) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, name);
    if (inode_num == -1) {
        print_error("Arquivo não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode || inode->type == INODE_DIR) {
        print_error("É um diretório, use rmdir");
        return -1;
    }
    
    /* Remover entrada do diretório */
    remove_directory_entry(ctx->disk, ctx->current_dir_inode, name);
    
    /* Liberar blocos do arquivo (incluindo indireção) */
    free_file_blocks(ctx->disk, inode);
    
    /* Deletar inode */
    delete_inode(ctx->disk, inode_num);
    
    printf("Arquivo deletado: %s\n", name);
    return 0;
}

/**
 * rmdir <nome> - Deletar diretório vazio
 */
int cmd_rmdir(ExecutionContext *ctx, const char *name) {
    if (!ctx || !ctx->disk || !name) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, name);
    if (inode_num == -1) {
        print_error("Diretório não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode || inode->type != INODE_DIR) {
        print_error("Não é um diretório");
        return -1;
    }
    
    /* Verificar se está vazio */
    if (!is_directory_empty(ctx->disk, inode_num)) {
        print_error("Diretório não está vazio");
        return -1;
    }
    
    /* Remover entrada do diretório pai */
    remove_directory_entry(ctx->disk, ctx->current_dir_inode, name);
    
    /* Liberar blocos do arquivo (incluindo indireção) */
    free_file_blocks(ctx->disk, inode);
    
    /* Deletar inode */
    delete_inode(ctx->disk, inode_num);
    
    printf("Diretório deletado: %s\n", name);
    return 0;
}

/**
 * chmod [+|-][ugo][rwx] <arquivo> - Alterar permissões
 */
int cmd_chmod(ExecutionContext *ctx, const char *mode, const char *filename) {
    if (!ctx || !ctx->disk || !mode || !filename) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, filename);
    if (inode_num == -1) {
        print_error("Arquivo não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode) {
        return -1;
    }
    
    /* Verificar se o usuário é o proprietário */
    char current_user[MAX_USERNAME];
    get_current_user(current_user, NULL);
    if (strcmp(current_user, inode->username) != 0) {
        print_error("Permissão negada: você não é o proprietário");
        return -1;
    }
    
    /* Alterar permissões */
    if (change_permissions(inode, mode) != 0) {
        print_error("Formato de permissões inválido");
        return -1;
    }
    
    printf("Permissões alteradas: %s -> %s\n", filename, mode);
    return 0;
}

/**
 * vi <arquivo> - Visualizar arquivo
 */
int cmd_vi(ExecutionContext *ctx, const char *filename) {
    if (!ctx || !ctx->disk || !filename) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, filename);
    if (inode_num == -1) {
        print_error("Arquivo não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode || inode->type != INODE_FILE) {
        print_error("Não é um arquivo regular");
        return -1;
    }
    
    printf("Visualizando arquivo: %s (%d bytes)\n", filename, inode->size);
    return 0;
}

/**
 * df - Espaço em disco
 */
int cmd_df(ExecutionContext *ctx) {
    if (!ctx || !ctx->disk) {
        print_error("Contexto inválido");
        return -1;
    }
    
    disk_info(ctx->disk);
    return 0;
}

/**
 * bad <numeroBloco> - Marcar bloco como defeituoso
 */
int cmd_bad(ExecutionContext *ctx, int block_number) {
    if (!ctx || !ctx->disk) {
        print_error("Contexto inválido");
        return -1;
    }
    
    mark_block_bad(ctx->disk, block_number);
    return 0;
}

/**
 * link -h|-s <origem> <destino> - Criar link
 */
int cmd_link(ExecutionContext *ctx, int hard_link, const char *source, const char *dest) {
    if (!ctx || !ctx->disk || !source || !dest) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int source_inode = find_inode_by_name(ctx->disk, ctx->current_dir_inode, source);
    if (source_inode == -1) {
        print_error("Arquivo de origem não encontrado");
        return -1;
    }
    
    if (hard_link) {
        /* Hard link */
        Inode *inode = get_inode(ctx->disk, source_inode);
        if (inode) {
            increment_link_count(inode);
        }
        add_directory_entry(ctx->disk, ctx->current_dir_inode, dest, source_inode, INODE_FILE);
        printf("Hard link criado: %s -> %s\n", dest, source);
    } else {
        /* Symbolic link */
        int symlink_inode = create_inode(ctx->disk, INODE_SYMLINK, "lrwxrwxrwx");
        if (symlink_inode == -1) {
            print_error("Erro ao criar inode de symlink");
            return -1;
        }
        
        Inode *inode = get_inode(ctx->disk, symlink_inode);
        if (inode) {
            inode->symlink_target = (char *)malloc(strlen(source) + 1);
            strcpy(inode->symlink_target, source);
        }
        
        add_directory_entry(ctx->disk, ctx->current_dir_inode, dest, symlink_inode, INODE_SYMLINK);
        printf("Symbolic link criado: %s -> %s\n", dest, source);
    }
    
    return 0;
}

/**
 * unlink -h|-s <nome> - Remover link
 */
int cmd_unlink(ExecutionContext *ctx, int hard_link, const char *name) {
    if (!ctx || !ctx->disk || !name) {
        print_error("Parâmetros inválidos");
        return -1;
    }
    
    int inode_num = find_inode_by_name(ctx->disk, ctx->current_dir_inode, name);
    if (inode_num == -1) {
        print_error("Link não encontrado");
        return -1;
    }
    
    Inode *inode = get_inode(ctx->disk, inode_num);
    if (!inode) {
        return -1;
    }
    
    if (hard_link) {
        /* Hard link */
        decrement_link_count(inode);
        if (inode->link_count == 0) {
            delete_inode(ctx->disk, inode_num);
        }
        printf("Hard link removido: %s\n", name);
    } else {
        /* Symbolic link */
        if (inode->type != INODE_SYMLINK) {
            print_error("Não é um symbolic link");
            return -1;
        }
        delete_inode(ctx->disk, inode_num);
        printf("Symbolic link removido: %s\n", name);
    }
    
    remove_directory_entry(ctx->disk, ctx->current_dir_inode, name);
    return 0;
}
