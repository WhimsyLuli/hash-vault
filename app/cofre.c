/* cofre.c: o programa (etapas 2 e 3).
 *
 *   ./cofre --get CHAVE
 *   ./cofre --add [--safe] CHAVE VALOR
 *   ./cofre --set CHAVE VALOR
 *   ./cofre --remove CHAVE
 *
 * Na saída padrão, só a resposta: o valor no --get, a chave nos outros.
 * O "senha: " e as mensagens de erro vão para a saída de erro.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "dict.h"
#include "segredo.h"
#include "monocypher.h"

#define ARQUIVO "safe.json"

enum {
    OK           = 0,   /* deu certo                                  */
    ERRO_USO     = 1,   /* operação desconhecida, argumentos errados  */
    ERRO_CHAVE   = 2,   /* --add de chave que existe; demais, ausente */
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada      */
    ERRO_ARQUIVO = 4    /* safe.json fora do formato                  */
};

typedef enum { OP_GET, OP_ADD, OP_SET, OP_REMOVE } Operacao;

typedef struct {
    Operacao op;
    int safe;              /* só no --add --safe */
    const char *chave;
    const char *valor;     /* só no --add e no --set */
} Comando;

static void uso(void) {
    fputs("uso: cofre --get CHAVE\n"
          "     cofre --add [--safe] CHAVE VALOR\n"
          "     cofre --set CHAVE VALOR\n"
          "     cofre --remove CHAVE\n", stderr);
}

/* Interpreta argv. 0 ok, -1 argumentos errados. */
static int interpretar(int argc, char **argv, Comando *c) {
    if (argc < 2) return -1;
    const char *op = argv[1];
    c->safe = 0;
    c->valor = NULL;

    if (strcmp(op, "--get") == 0 && argc == 3) {
        c->op = OP_GET;
        c->chave = argv[2];
    } else if (strcmp(op, "--remove") == 0 && argc == 3) {
        c->op = OP_REMOVE;
        c->chave = argv[2];
    } else if (strcmp(op, "--set") == 0 && argc == 4) {
        c->op = OP_SET;
        c->chave = argv[2];
        c->valor = argv[3];
    } else if (strcmp(op, "--add") == 0 && argc >= 4
               && strcmp(argv[2], "--safe") == 0) {
        if (argc != 5) return -1;          /* --add --safe CHAVE VALOR */
        c->op = OP_ADD;
        c->safe = 1;
        c->chave = argv[3];
        c->valor = argv[4];
    } else if (strcmp(op, "--add") == 0 && argc == 4) {
        c->op = OP_ADD;
        c->chave = argv[2];
        c->valor = argv[3];
    } else {
        return -1;
    }
    return 0;
}

/* Pede a senha e confere se ela abre a entrada segura e. Devolve o texto
   em claro (quem chama apaga e libera) ou NULL, com *codigo preenchido. */
static char *abrir(const char *senha, const char *chave, const Entrada *e,
                   int *codigo) {
    char *claro = segredo_decifrar(senha, chave, e);
    if (claro == NULL) {
        fprintf(stderr, "cofre: senha incorreta ou entrada adulterada\n");
        *codigo = ERRO_SENHA;
    }
    return claro;
}

/* Apaga e libera um texto decifrado. */
static void descartar(char *claro) {
    if (claro == NULL) return;
    crypto_wipe(claro, strlen(claro));
    free(claro);
}

/* Executa o comando sobre d. Preenche *mudou se o arquivo precisa ser
   gravado. Devolve o código de saída. */
static int executar(Dict *d, const Comando *c, int *mudou) {
    char senha[SEGREDO_MAX_SENHA];
    int codigo = OK;
    int pediu_senha = 0;
    const Entrada *atual = dict_buscar(d, c->chave);
    *mudou = 0;

    /* 1. a chave existe (ou não, no --add)? Nenhuma senha é pedida. */
    if (c->op == OP_ADD && atual != NULL) {
        fprintf(stderr, "cofre: a chave \"%s\" já existe\n", c->chave);
        return ERRO_CHAVE;
    }
    if (c->op != OP_ADD && atual == NULL) {
        fprintf(stderr, "cofre: a chave \"%s\" não existe\n", c->chave);
        return ERRO_CHAVE;
    }

    /* 2. a senha só é pedida se a entrada é (ou será) segura */
    int segura = (c->op == OP_ADD) ? c->safe : atual->safe;
    if (segura) {
        if (segredo_ler_senha(senha, sizeof senha) != 0) {
            fprintf(stderr, "cofre: não foi possível ler a senha\n");
            return ERRO_USO;
        }
        pediu_senha = 1;
    }

    switch (c->op) {
    case OP_GET:
        if (segura) {
            char *claro = abrir(senha, c->chave, atual, &codigo);
            if (claro != NULL) {
                printf("%s\n", claro);
                descartar(claro);
            }
        } else {
            printf("%s\n", atual->valor);
        }
        break;

    case OP_REMOVE:
        if (segura) {             /* só remove quem sabe a senha */
            char *claro = abrir(senha, c->chave, atual, &codigo);
            if (claro == NULL) break;
            descartar(claro);
        }
        dict_remover(d, c->chave);
        *mudou = 1;
        break;

    case OP_ADD:
    case OP_SET: {
        /* --set mantém o modo da entrada; seguro: confere a senha antes */
        if (c->op == OP_SET && segura) {
            char *claro = abrir(senha, c->chave, atual, &codigo);
            if (claro == NULL) break;
            descartar(claro);
        }
        Entrada nova = { 0, NULL, NULL, NULL };
        int r;
        if (segura) {
            if (segredo_cifrar(senha, c->chave, c->valor, &nova) != 0) {
                fprintf(stderr, "cofre: falha ao cifrar\n");
                codigo = ERRO_USO;
                break;
            }
            r = dict_inserir(d, c->chave, &nova);
            free(nova.valor);
            free(nova.sal);
            free(nova.nonce);
        } else {
            nova.valor = (char *)c->valor;   /* dict_inserir copia */
            r = dict_inserir(d, c->chave, &nova);
        }
        if (r < 0) {
            fprintf(stderr, "cofre: sem memória\n");
            codigo = ERRO_USO;
            break;
        }
        *mudou = 1;
        break;
    }
    }

    if (pediu_senha) crypto_wipe(senha, sizeof senha);
    return codigo;
}

int main(int argc, char **argv) {
    Comando c;
    if (interpretar(argc, argv, &c) != 0) {
        uso();
        return ERRO_USO;
    }

    Dict *d = dict_criar(0);
    if (d == NULL) {
        fprintf(stderr, "cofre: sem memória\n");
        return ERRO_USO;
    }
    if (arquivo_carregar(ARQUIVO, d) != 0) {
        fprintf(stderr, "cofre: %s fora do formato\n", ARQUIVO);
        dict_destruir(d);
        return ERRO_ARQUIVO;
    }

    int mudou = 0;
    int codigo = executar(d, &c, &mudou);

    if (codigo == OK && mudou) {
        if (arquivo_salvar(ARQUIVO, d) != 0) {
            fprintf(stderr, "cofre: não foi possível gravar %s\n", ARQUIVO);
            codigo = ERRO_ARQUIVO;
        } else {
            printf("%s\n", c.chave);   /* a chave só sai depois de gravar */
        }
    }

    dict_destruir(d);
    return codigo;
}
