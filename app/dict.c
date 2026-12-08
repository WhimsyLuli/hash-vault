/* dict.c: a tabela hash do grupo (etapa 1).
 *
 * Escolhas (justificadas no RELATORIO.md):
 *   - função hash: djb2 (h = h * 33 + byte), aplicada aos bytes da chave,
 *     com aritmética de 64 bits sem sinal;
 *   - colisões: encadeamento separado (cada balde é uma lista ligada);
 *   - redimensionamento: a tabela dobra quando a próxima inserção levaria
 *     o fator de carga n/m acima de 0,75, e todas as chaves são
 *     reespalhadas com a MESMA função hash usada na busca.
 *
 * Teste com:  make etapa1   (ou make etapa1 SAN=1)
 */
#include "dict.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CAPACIDADE_MINIMA 8      /* número mínimo de baldes            */
#define CARGA_MAXIMA      0.75   /* limite de n/m antes de dobrar      */

typedef struct No {
    char *chave;          /* cópia da chave, dona do dicionário       */
    Entrada ent;          /* cópias de valor, sal e nonce             */
    struct No *prox;      /* próximo nó do mesmo balde                */
} No;

struct Dict {
    No **vetor;           /* m baldes; cada um é uma lista ligada     */
    size_t n;             /* pares guardados                          */
    size_t m;             /* número de baldes                         */
};

/* ------------------------------------------------------------------ */
/* Funções auxiliares (só deste arquivo)                               */

/* djb2: h = h * 33 + c, começando em 5381. */
static uint64_t hash_bytes(const char *chave) {
    uint64_t h = 5381;
    for (const unsigned char *p = (const unsigned char *)chave; *p; p++)
        h = h * 33 + *p;
    return h;
}

/* Balde da chave numa tabela de m baldes. Usada na inserção, na busca,
   na remoção E no redimensionamento: a mesma função em todos. */
static size_t balde(const char *chave, size_t m) {
    return (size_t)(hash_bytes(chave) % m);
}

/* Cópia de um texto com malloc; NULL continua NULL. */
static char *copiar(const char *s) {
    if (s == NULL) return NULL;
    size_t tam = strlen(s) + 1;
    char *c = malloc(tam);
    if (c != NULL) memcpy(c, s, tam);
    return c;
}

/* Libera os campos de uma entrada guardada no dicionário. */
static void liberar_entrada(Entrada *e) {
    free(e->valor);
    free(e->sal);
    free(e->nonce);
    e->valor = e->sal = e->nonce = NULL;
}

/* Preenche dst com cópias dos textos de src. 0 ok, -1 sem memória
   (nesse caso dst fica intacto). */
static int copiar_entrada(Entrada *dst, const Entrada *src) {
    Entrada c;
    c.safe  = src->safe;
    c.valor = copiar(src->valor);
    c.sal   = copiar(src->sal);
    c.nonce = copiar(src->nonce);
    if ((src->valor != NULL && c.valor == NULL)
        || (src->sal != NULL && c.sal == NULL)
        || (src->nonce != NULL && c.nonce == NULL)) {
        liberar_entrada(&c);
        return -1;
    }
    *dst = c;
    return 0;
}

/* Dobra o número de baldes e reespalha todos os nós (sem copiar
   chaves nem valores: só os ponteiros prox mudam). 0 ok, -1 sem
   memória (nesse caso a tabela antiga continua valendo). */
static int redimensionar(Dict *d, size_t nova_m) {
    No **novo = calloc(nova_m, sizeof(No *));
    if (novo == NULL) return -1;

    for (size_t i = 0; i < d->m; i++) {
        No *atual = d->vetor[i];
        while (atual != NULL) {
            No *prox = atual->prox;
            size_t pos = balde(atual->chave, nova_m);
            atual->prox = novo[pos];
            novo[pos] = atual;
            atual = prox;
        }
    }

    free(d->vetor);              /* o vetor antigo não serve mais */
    d->vetor = novo;
    d->m = nova_m;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Funções de dict.h                                                   */

Dict *dict_criar(size_t capacidade) {
    /* capacidade é uma dica de quantos pares virão: escolhemos m para
       que esses pares caibam sem passar de CARGA_MAXIMA */
    size_t m = CAPACIDADE_MINIMA;
    while ((double)capacidade > CARGA_MAXIMA * (double)m) m *= 2;

    Dict *d = malloc(sizeof *d);
    if (d == NULL) return NULL;

    d->vetor = calloc(m, sizeof(No *));
    if (d->vetor == NULL) {
        free(d);
        return NULL;
    }
    d->n = 0;
    d->m = m;
    return d;
}

void dict_destruir(Dict *d) {
    if (d == NULL) return;

    for (size_t i = 0; i < d->m; i++) {
        No *atual = d->vetor[i];
        while (atual != NULL) {
            No *prox = atual->prox;
            liberar_entrada(&atual->ent);
            free(atual->chave);
            free(atual);
            atual = prox;
        }
    }
    free(d->vetor);
    free(d);
}

int dict_inserir(Dict *d, const char *chave, const Entrada *e) {
    if (d == NULL || chave == NULL || e == NULL) return -1;

    size_t pos = balde(chave, d->m);

    /* 1. A chave já existe? Troca a Entrada (devolve 0). */
    for (No *atual = d->vetor[pos]; atual != NULL; atual = atual->prox) {
        if (strcmp(atual->chave, chave) == 0) {
            Entrada nova;
            if (copiar_entrada(&nova, e) != 0) return -1;
            liberar_entrada(&atual->ent);
            atual->ent = nova;
            return 0;
        }
    }

    /* 2. Chave nova: se n + 1 passar do limite, dobra antes de inserir. */
    if ((double)(d->n + 1) > CARGA_MAXIMA * (double)d->m) {
        if (redimensionar(d, d->m * 2) != 0) return -1;
        pos = balde(chave, d->m);        /* m mudou: recalcula o balde */
    }

    No *novo = malloc(sizeof *novo);
    if (novo == NULL) return -1;
    novo->chave = copiar(chave);
    if (novo->chave == NULL || copiar_entrada(&novo->ent, e) != 0) {
        free(novo->chave);
        free(novo);
        return -1;
    }

    /* insere no início da lista do balde: O(1) */
    novo->prox = d->vetor[pos];
    d->vetor[pos] = novo;
    d->n++;
    return 1;
}

const Entrada *dict_buscar(const Dict *d, const char *chave) {
    if (d == NULL || chave == NULL) return NULL;

    for (No *atual = d->vetor[balde(chave, d->m)]; atual != NULL;
         atual = atual->prox) {
        if (strcmp(atual->chave, chave) == 0) return &atual->ent;
    }
    return NULL;
}

int dict_remover(Dict *d, const char *chave) {
    if (d == NULL || chave == NULL) return 0;

    /* ponteiro para o ponteiro: remove sem tratar o primeiro à parte */
    No **elo = &d->vetor[balde(chave, d->m)];
    while (*elo != NULL) {
        No *atual = *elo;
        if (strcmp(atual->chave, chave) == 0) {
            *elo = atual->prox;
            liberar_entrada(&atual->ent);
            free(atual->chave);
            free(atual);
            d->n--;
            return 1;
        }
        elo = &atual->prox;
    }
    return 0;
}

size_t dict_tamanho(const Dict *d) {
    return d == NULL ? 0 : d->n;
}

double dict_carga(const Dict *d) {
    if (d == NULL || d->m == 0) return 0.0;
    return (double)d->n / (double)d->m;
}

void dict_percorrer(const Dict *d,
                    void (*visitar)(const char *chave,
                                    const Entrada *e, void *ctx),
                    void *ctx) {
    if (d == NULL || visitar == NULL) return;

    for (size_t i = 0; i < d->m; i++) {
        for (No *atual = d->vetor[i]; atual != NULL; atual = atual->prox)
            visitar(atual->chave, &atual->ent, ctx);
    }
}
