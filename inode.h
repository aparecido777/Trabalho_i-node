#ifndef INODE_H
#define INODE_H

#include <time.h>

#define MAX_FILENAME 256
#define MAX_USERNAME 64
#define MAX_POINTERS 8
#define MAX_DIR_ENTRIES 10
#define MAX_INDIRECT_POINTERS 10
#define DEFAULT_NUM_BLOCKS 1000
#define DEFAULT_BLOCK_SIZE 10

/* Tipos de blocos */
typedef enum {
    BLOCK_FREE = 'F',    /* Free */
    BLOCK_BAD = 'B',     /* Bad */
    BLOCK_INODE = 'I',   /* Inode */
    BLOCK_FILE = 'A'     /* Arquivo (A de Arquivo) */
} BlockType;

/* Tipos de inode */
typedef enum {
    INODE_FILE = 1,
    INODE_DIR = 2,
    INODE_SYMLINK = 3
} InodeType;

/* Estrutura de Bloco */
typedef struct {
    int block_number;
    BlockType type;
    char *content;  /* Conteúdo do bloco (para dados) */
} Block;

/* Estrutura de Inode */
typedef struct {
    int inode_number;
    InodeType type;
    
    /* Header de atributos */
    char permissions[10];  /* RWX format: -rwxrwxrwx */
    time_t created_time;
    int size;              /* Tamanho em bytes */
    char username[MAX_USERNAME];
    char groupname[MAX_USERNAME];
    int link_count;        /* Contador de links físicos */
    
    /* Ponteiros para blocos */
    int pointers[MAX_POINTERS];  /* -1 se não alocado */
    
    /* Para symlinks */
    char *symlink_target;
} Inode;

/* Estrutura de Entrada de Diretório */
typedef struct DirectoryEntry {
    char name[MAX_FILENAME];
    int inode_number;
    InodeType type;
    struct DirectoryEntry *next;  /* Lista encadeada */
} DirectoryEntry;

/* Nó da Pilha de Blocos Livres */
typedef struct FreeBlockNode {
    int block_number;
    struct FreeBlockNode *next;
} FreeBlockNode;

/* Estrutura de Disco */
typedef struct {
    int num_blocks;
    int block_size;
    Block *blocks;
    Inode *inodes;
    int num_inodes;
    FreeBlockNode *free_blocks_stack;  /* Pilha de blocos livres */
} Disk;

/* Estrutura de Contexto de Execução */
typedef struct {
    Disk *disk;
    int current_dir_inode;  /* Inode do diretório atual */
    char username[MAX_USERNAME];
    char groupname[MAX_USERNAME];
} ExecutionContext;

/* Funções de Inicialização */
Disk* disk_init(int num_blocks, int block_size);
void disk_free(Disk *disk);

/* Funções de Gerenciamento de Blocos */
int allocate_block(Disk *disk);
void free_block(Disk *disk, int block_number);
void mark_block_bad(Disk *disk, int block_number);

/* Funções de Gerenciamento de Inodes */
int create_inode(Disk *disk, InodeType type, const char *permissions);
Inode* get_inode(Disk *disk, int inode_number);
void delete_inode(Disk *disk, int inode_number);

/* Funções de Diretório */
DirectoryEntry* get_directory_entries(Disk *disk, int dir_inode);
int add_directory_entry(Disk *disk, int dir_inode, const char *name, int target_inode, InodeType type);
int remove_directory_entry(Disk *disk, int dir_inode, const char *name);
int find_inode_by_name(Disk *disk, int dir_inode, const char *name);
int is_directory_empty(Disk *disk, int dir_inode);
void list_directory(Disk *disk, int dir_inode, int long_format);
void disk_info(Disk *disk);

/* Funções de Comando */
int cmd_touch(ExecutionContext *ctx, const char *name, int size);
int cmd_mkdir(ExecutionContext *ctx, const char *name);
int cmd_cd(ExecutionContext *ctx, const char *path);
int cmd_ls(ExecutionContext *ctx, int long_format);
int cmd_rm(ExecutionContext *ctx, const char *name);
int cmd_rmdir(ExecutionContext *ctx, const char *name);
int cmd_chmod(ExecutionContext *ctx, const char *mode, const char *filename);
int cmd_vi(ExecutionContext *ctx, const char *filename);
int cmd_df(ExecutionContext *ctx);
int cmd_bad(ExecutionContext *ctx, int block_number);
int cmd_link(ExecutionContext *ctx, int hard_link, const char *source, const char *dest);
int cmd_unlink(ExecutionContext *ctx, int hard_link, const char *name);

/* Funções de Relatório */
void report_blocks_per_file(Disk *disk, int inode_number);
void report_max_file_size(Disk *disk);
void report_file_integrity(Disk *disk);
void report_lost_blocks(Disk *disk);
void report_all_blocks(Disk *disk);
void report_files_and_dirs(Disk *disk);
void report_directory_tree(Disk *disk);
void report_links(Disk *disk);

/* Funções de Alocação Indireta */
int allocate_file_blocks(Disk *disk, Inode *inode, int size);
void free_file_blocks(Disk *disk, Inode *inode);
int get_total_file_blocks(Inode *inode);

/* Funções de Permissões */
void set_current_user(const char *username, const char *groupname);
void get_current_user(char *username, char *groupname);
int check_permission(Inode *inode, char action);
int can_read(Inode *inode);
int can_write(Inode *inode);
int can_execute(Inode *inode);
int change_permissions(Inode *inode, const char *mode_str);
void print_permissions(Inode *inode);

/* Funções de Persistência */
int save_disk(Disk *disk);
int load_disk(Disk *disk);
int delete_persistence_file();
int persistence_file_exists();

/* Funções de Acesso a Blocos de Diretório */
typedef struct {
    char entries[MAX_DIR_ENTRIES][MAX_FILENAME + 10];
    int count;
} DirectoryBlock;

DirectoryBlock** get_dir_blocks();
void set_dir_block(int block_num, DirectoryBlock *block);

/* Funções de Histórico */
void add_to_history(const char *command);
const char* get_previous_command();
const char* get_next_command();
void clear_history();
void print_history();
int get_history_size();
const char* get_command_at_index(int index);
const char* search_history(const char *pattern);
int save_history(const char *filename);
int load_history(const char *filename);

/* Funções Auxiliares */
void print_error(const char *message);
void print_success(const char *message);
void free_directory_entries(DirectoryEntry *entries);
void free_free_blocks_stack(FreeBlockNode *stack);
int get_file_blocks_count(Inode *inode);
void increment_link_count(Inode *inode);
void decrement_link_count(Inode *inode);

#endif /* INODE_H */
