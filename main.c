#include "inode.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

#define MAX_COMMAND_LENGTH 1024
#define MAX_TOKENS 20

/**
 * Processa e executa um comando
 */
int process_command(ExecutionContext *ctx, const char *command_line) {
    if (!ctx || !command_line) {
        return -1;
    }
    
    char *line_copy = (char *)malloc(strlen(command_line) + 1);
    if (!line_copy) {
        print_error("Erro ao alocar memória");
        return -1;
    }
    
    strcpy(line_copy, command_line);
    
    /* Dividir em tokens */
    char *tokens[MAX_TOKENS];
    int token_count = 0;
    char *token = strtok(line_copy, " ");
    
    while (token && token_count < MAX_TOKENS) {
        tokens[token_count] = token;
        token_count++;
        token = strtok(NULL, " ");
    }
    
    if (token_count == 0) {
        free(line_copy);
        return 0;
    }
    
    const char *cmd = tokens[0];
    int result = 0;
    
    /* Processar comandos */
    if (strcmp(cmd, "touch") == 0) {
        if (token_count >= 3) {
            int size = atoi(tokens[2]);
            result = cmd_touch(ctx, tokens[1], size);
        } else {
            print_error("Uso: touch <nome> <tamanho>");
        }
    }
    else if (strcmp(cmd, "mkdir") == 0) {
        if (token_count >= 2) {
            result = cmd_mkdir(ctx, tokens[1]);
        } else {
            print_error("Uso: mkdir <nome>");
        }
    }
    else if (strcmp(cmd, "cd") == 0) {
        if (token_count >= 2) {
            result = cmd_cd(ctx, tokens[1]);
        } else {
            print_error("Uso: cd <nome>");
        }
    }
    else if (strcmp(cmd, "ls") == 0) {
        int long_format = (token_count >= 2 && strcmp(tokens[1], "-l") == 0);
        result = cmd_ls(ctx, long_format);
    }
    else if (strcmp(cmd, "rm") == 0) {
        if (token_count >= 2) {
            result = cmd_rm(ctx, tokens[1]);
        } else {
            print_error("Uso: rm <nome>");
        }
    }
    else if (strcmp(cmd, "rmdir") == 0) {
        if (token_count >= 2) {
            result = cmd_rmdir(ctx, tokens[1]);
        } else {
            print_error("Uso: rmdir <nome>");
        }
    }
    else if (strcmp(cmd, "chmod") == 0) {
        if (token_count >= 3) {
            result = cmd_chmod(ctx, tokens[1], tokens[2]);
        } else {
            print_error("Uso: chmod <modo> <arquivo>");
        }
    }
    else if (strcmp(cmd, "vi") == 0) {
        if (token_count >= 2) {
            result = cmd_vi(ctx, tokens[1]);
        } else {
            print_error("Uso: vi <arquivo>");
        }
    }
    else if (strcmp(cmd, "df") == 0) {
        result = cmd_df(ctx);
    }
    else if (strcmp(cmd, "bad") == 0) {
        if (token_count >= 2) {
            int block_num = atoi(tokens[1]);
            result = cmd_bad(ctx, block_num);
        } else {
            print_error("Uso: bad <numero_bloco>");
        }
    }
    else if (strcmp(cmd, "link") == 0) {
        if (token_count >= 4) {
            int hard_link = (strcmp(tokens[1], "-h") == 0);
            result = cmd_link(ctx, hard_link, tokens[2], tokens[3]);
        } else {
            print_error("Uso: link -h|-s <origem> <destino>");
        }
    }
    else if (strcmp(cmd, "unlink") == 0) {
        if (token_count >= 3) {
            int hard_link = (strcmp(tokens[1], "-h") == 0);
            result = cmd_unlink(ctx, hard_link, tokens[2]);
        } else {
            print_error("Uso: unlink -h|-s <nome>");
        }
    }
    else if (strcmp(cmd, "report") == 0) {
        if (token_count >= 2) {
            int report_num = atoi(tokens[1]);
            
            switch (report_num) {
                case 1:
                    report_blocks_per_file(ctx->disk, 0);
                    break;
                case 2:
                    report_max_file_size(ctx->disk);
                    break;
                case 3:
                    report_file_integrity(ctx->disk);
                    break;
                case 4:
                    report_lost_blocks(ctx->disk);
                    break;
                case 5:
                    report_all_blocks(ctx->disk);
                    break;
                case 6:
                    report_files_and_dirs(ctx->disk);
                    break;
                case 7:
                    report_directory_tree(ctx->disk);
                    break;
                case 8:
                    report_links(ctx->disk);
                    break;
                default:
                    print_error("Número de relatório inválido (1-8)");
            }
        } else {
            print_error("Uso: report <1-8>");
        }
    }
    else if (strcmp(cmd, "save") == 0) {
        if (save_disk(ctx->disk) == 0) {
            print_success("Disco salvo com sucesso");
        } else {
            print_error("Erro ao salvar disco");
        }
    }
    else if (strcmp(cmd, "load") == 0) {
        if (load_disk(ctx->disk) == 0) {
            print_success("Disco carregado com sucesso");
        } else {
            print_error("Erro ao carregar disco");
        }
    }
    else if (strcmp(cmd, "history") == 0) {
        print_history();
    }
    else if (strcmp(cmd, "help") == 0) {
        printf("\n=== Comandos Disponíveis ===\n");
        printf("touch <nome> <tamanho>     - Criar arquivo\n");
        printf("mkdir <nome>               - Criar diretório\n");
        printf("cd <nome>|..|/             - Navegar\n");
        printf("ls [-l]                    - Listar arquivos\n");
        printf("rm <nome>                  - Deletar arquivo\n");
        printf("rmdir <nome>               - Deletar diretório vazio\n");
        printf("chmod <modo> <arquivo>     - Alterar permissões\n");
        printf("vi <arquivo>               - Visualizar arquivo\n");
        printf("df                         - Espaço em disco\n");
        printf("bad <numero>               - Marcar bloco como defeituoso\n");
        printf("link -h|-s <src> <dst>     - Criar link\n");
        printf("unlink -h|-s <nome>        - Remover link\n");
        printf("report <1-8>               - Gerar relatório\n");
        printf("save                       - Salvar disco em arquivo\n");
        printf("load                       - Carregar disco de arquivo\n");
        printf("history                    - Mostrar histórico de comandos\n");
        printf("help                       - Mostrar ajuda\n");
        printf("exit                       - Sair\n");
        printf("============================\n\n");
    }
    else if (strcmp(cmd, "exit") == 0) {
        result = 1;  /* Sinal para sair */
    }
    else {
        print_error("Comando desconhecido");
    }
    
    free(line_copy);
    return result;
}

/**
 * Executa comando (sem fork para manter estado compartilhado)
 */
int execute_command_with_fork(ExecutionContext *ctx, const char *command_line) {
    /* Executar diretamente no processo pai para manter estado */
    return process_command(ctx, command_line);
}

/**
 * Loop principal do prompt
 */
void prompt_loop(ExecutionContext *ctx) {
    char command_line[MAX_COMMAND_LENGTH];
    
    printf("\n");
    printf("╔════════════════════════════════════════╗\n");
    printf("║   Simulador de Sistema de Arquivos    ║\n");
    printf("║          com iNode (C)                ║\n");
    printf("╚════════════════════════════════════════╝\n");
    printf("\nDigite 'help' para ver os comandos disponíveis.\n\n");
    
    /* Carregar histórico anterior */
    load_history(".inode_history");
    
    while (1) {
        printf("inode> ");
        fflush(stdout);
        
        if (fgets(command_line, sizeof(command_line), stdin) == NULL) {
            break;
        }
        
        /* Remover newline */
        size_t len = strlen(command_line);
        if (len > 0 && command_line[len - 1] == '\n') {
            command_line[len - 1] = '\0';
        }
        
        /* Ignorar linhas vazias */
        if (strlen(command_line) == 0) {
            continue;
        }
        
        /* Adicionar ao histórico */
        add_to_history(command_line);
        
        /* Executar comando com fork/wait */
        int result = execute_command_with_fork(ctx, command_line);
        
        if (result == 1) {
            printf("Saindo...\n");
            break;
        }
    }
    
    /* Salvar histórico antes de sair */
    save_history(".inode_history");
}

/**
 * Função principal
 */
int main() {
    int num_blocks = DEFAULT_NUM_BLOCKS;
    int block_size = DEFAULT_BLOCK_SIZE;
    
    printf("\n╔════════════════════════════════════════╗\n");
    printf("║   Simulador de Sistema de Arquivos    ║\n");
    printf("║          com iNode (C)                ║\n");
    printf("╚════════════════════════════════════════╝\n\n");
    
    /* Perguntar tamanho do disco */
    printf("Digite o número de blocos (padrão %d): ", DEFAULT_NUM_BLOCKS);
    fflush(stdout);
    
    char input[32];
    if (fgets(input, sizeof(input), stdin) != NULL) {
        int value = atoi(input);
        if (value > 0) {
            num_blocks = value;
        }
    }
    
    printf("Digite o tamanho de cada bloco em bytes (padrão %d): ", DEFAULT_BLOCK_SIZE);
    fflush(stdout);
    
    if (fgets(input, sizeof(input), stdin) != NULL) {
        int value = atoi(input);
        if (value > 0) {
            block_size = value;
        }
    }
    
    /* Inicializar disco */
    Disk *disk = disk_init(num_blocks, block_size);
    if (!disk) {
        print_error("Falha ao inicializar disco");
        return 1;
    }
    
    /* Criar contexto de execução */
    ExecutionContext ctx;
    ctx.disk = disk;
    ctx.current_dir_inode = 0;  /* Raiz */
    strcpy(ctx.username, "root");
    strcpy(ctx.groupname, "root");
    
    /* Loop principal */
    prompt_loop(&ctx);
    
    /* Liberar recursos */
    disk_free(disk);
    
    printf("Programa finalizado.\n");
    return 0;
}
