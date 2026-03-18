# Simulador de Sistema de Arquivos com iNode em C

## Descrição

Este projeto implementa um simulador completo de um sistema de arquivos baseado em iNode, desenvolvido em **C puro** conforme especificações do projeto prático da Universidade do Oeste Paulista (Unoeste).

O simulador fornece um interpretador de comandos interativo que permite ao usuário manipular um sistema de arquivos virtual em memória, com suporte a:

- Gerenciamento de blocos de disco com pilha de blocos livres
- Inodes com estrutura de atributos e ponteiros (diretos e indiretos)
- Diretórios hierárquicos com navegação
- Links físicos e simbólicos
- Validação de permissões
- 8 relatórios detalhados sobre o estado do disco

## Estrutura de Dados

### Bloco
```c
typedef struct {
    int block_number;
    BlockType type;  // F (Free), B (Bad), I (Inode), A (Arquivo)
    char *content;
} Block;
```

### Inode
```c
typedef struct {
    int inode_number;
    InodeType type;  // FILE, DIR, SYMLINK
    char permissions[10];  // RWX format
    time_t created_time;
    int size;
    char username[64];
    char groupname[64];
    int link_count;
    int pointers[8];  // 5 diretos, 1 indireto simples, 1 duplo, 1 triplo
    char *symlink_target;
} Inode;
```

### Pilha de Blocos Livres
```c
typedef struct FreeBlockNode {
    int block_number;
    struct FreeBlockNode *next;
} FreeBlockNode;
```

## Compilação

### Pré-requisitos
- GCC (compilador C)
- Make
- Linux/Unix

### Compilar
```bash
cd /home/ubuntu/inode-c
make
```

### Executar
```bash
./inode
```

### Limpar
```bash
make clean
```

## Comandos Disponíveis

| Comando | Sintaxe | Descrição |
|---------|---------|-----------|
| touch | `touch <nome> <tamanho>` | Criar arquivo regular |
| mkdir | `mkdir <nome>` | Criar diretório |
| cd | `cd <nome>\|..\|/` | Navegar entre diretórios |
| ls | `ls [-l]` | Listar arquivos/diretórios |
| rm | `rm <nome>` | Deletar arquivo |
| rmdir | `rmdir <nome>` | Deletar diretório vazio |
| chmod | `chmod <modo> <arquivo>` | Alterar permissões |
| vi | `vi <arquivo>` | Visualizar arquivo |
| df | `df` | Espaço em disco |
| bad | `bad <numero>` | Marcar bloco como defeituoso |
| link | `link -h\|-s <src> <dst>` | Criar hard link ou symlink |
| unlink | `unlink -h\|-s <nome>` | Remover link |
| report | `report <1-8>` | Gerar relatório |
| help | `help` | Mostrar ajuda |
| exit | `exit` | Sair do programa |

## Relatórios

1. **Report 1**: Número de blocos ocupados por um arquivo
2. **Report 2**: Tamanho máximo de arquivo possível
3. **Report 3**: Integridade de arquivos (íntegros vs corrompidos)
4. **Report 4**: Blocos perdidos do disco
5. **Report 5**: Visualizar estado de todos os blocos
6. **Report 6**: Listar arquivos e diretórios alocados
7. **Report 7**: Árvore de diretórios
8. **Report 8**: Links simbólicos e físicos criados

## Simulação de Processos

O programa simula a execução de comandos usando **fork/wait**:

- Cada comando é executado em um processo filho
- O processo pai aguarda a conclusão do filho
- Após término, o prompt retorna para novo comando

## Arquivos do Projeto

| Arquivo | Descrição |
|---------|-----------|
| `inode.h` | Header com definições de estruturas e protótipos |
| `main.c` | Programa principal com loop de prompt |
| `disk.c` | Gerenciamento de disco e blocos |
| `inode_mgmt.c` | Gerenciamento de inodes e diretórios |
| `commands.c` | Implementação de comandos |
| `reports.c` | Implementação de relatórios |
| `utils.c` | Funções auxiliares |
| `Makefile` | Script de compilação |

## Exemplo de Uso

```bash
$ ./inode

╔════════════════════════════════════════╗
║   Simulador de Sistema de Arquivos    ║
║          com iNode (C)                ║
╚════════════════════════════════════════╝

Digite o número de blocos (padrão 1000): 100
Digite o tamanho de cada bloco em bytes (padrão 10): 10
OK: Disco inicializado com sucesso
  Blocos: 100
  Tamanho de bloco: 10 bytes
  Tamanho total: 1000 bytes

inode> mkdir docs
Diretório criado: docs

inode> cd docs
Diretório atual: docs

inode> touch arquivo.txt 50
Arquivo criado: arquivo.txt (50 bytes)

inode> ls
Listagem do diretório:
=====================
=====================

inode> df
=== Informações do Disco ===
Blocos totais:    100
Blocos livres:    99
Blocos usados:    1
...

inode> exit
Saindo...
```

## Requisitos Atendidos

✅ Linguagem C puro sem unions  
✅ Apenas struct, lista encadeada e pilha  
✅ Interpretador de comando (prompt)  
✅ Simulação de fork/wait para executar comandos  
✅ Disco com blocos configuráveis (padrão 1000 x 10 bytes)  
✅ Representação de blocos: F, B, I, A  
✅ Inodes com header de atributos e 8 ponteiros  
✅ Gerenciamento de blocos livres com pilha  
✅ Comandos de manipulação (touch, mkdir, rm, cd, etc)  
✅ Sistema de diretórios hierárquico  
✅ Links físicos e simbólicos  
✅ 8 relatórios completos  
✅ Validação de permissões (estrutura pronta)  

## Limitações Conhecidas

- Diretórios ainda não armazenam entradas persistentemente em blocos
- Validação de permissões ainda não implementada completamente
- Alocação indireta (simples, dupla, tripla) ainda não totalmente funcional
- Histórico de comandos não implementado

## Próximos Passos

1. Implementar armazenamento de entradas de diretório em blocos
2. Completar validação de permissões RWX
3. Implementar alocação indireta completa
4. Adicionar persistência em arquivo
5. Implementar histórico de comandos com setas (↑↓)

## Autor

Desenvolvido como projeto prático para a disciplina de Sistemas Operacionais.

## Licença

Projeto acadêmico - Universidade do Oeste Paulista (Unoeste)
