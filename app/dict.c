/* dict.c: a tabela hash do grupo (etapa 1).
 *
 * Implemente aqui todas as funções de dict.h. Escolha a função hash e o
 * tratamento de colisões (encadeamento ou endereçamento aberto) com a
 * ajuda de algoritmos_hash.html e cenarios.html, e justifique no
 * RELATORIO.md. Teste com:  make etapa1   (ou make etapa1 SAN=1)
 */


#include "dict.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>




typedef struct No {
    char *chave;
    Entrada ent;
    struct No *prox;
} No;

typedef struct Dict {
    No **vetor;
    size_t n;
    size_t m;
} Dict;

//FUNÇÕES NÃO PREVISTAS NO .H


void teste_distribuicao_baldes(const Dict *d) {//verificar como as estradas se distribuem nos baldes 

    if (d == NULL) {
        return;
    }

    for (size_t i = 0; i < d->m; i++) {
        No *atual = d->vetor[i];
        printf("Balde %zu : ", i);
        int soma = 0;

        while (atual != NULL) {
            soma++;
            atual = atual->prox;
        }
        printf("%d\n", soma);
    }
}


char *copiar(const char *s) { //ajuda a copiar os valores recebidos de argv
    if (s == NULL) return NULL;

    char *c = malloc(strlen(s) + 1);
    if (c != NULL) strcpy(c, s);

    return c;
}

size_t dict_capacidade(const Dict *d) { /// CUIDADO. ESSA AQUI É UMA FUNÇÃO QUE É USADA DIRETAMENTE EM MAIN DE COFRE.C, sem passar por dict.h, o que é errado, usada só para testes enquanto ainda não tem como gravar,  ela também é inicializada em cofre.c
    if (d == NULL) {
        return 0;
    }

    return d->m;
}

int hash_com_capacidade(const char *chave, size_t capacidade) {
    int soma = 0;

    for (int i = 0; chave[i] != '\0'; i++) {
        soma += (unsigned char)chave[i];
    }

    return soma % capacidade;
}


int dict_redimensionar(Dict *d){
    if( d == NULL){
        return 0;
    }

    size_t novaCapacidade = d->m * 2;
    No **novoVetor = calloc(novaCapacidade, sizeof(No *));

    if (novoVetor == NULL){
        return 0;
    }

    for( size_t i = 0 ; i < d->m; i++){
        No *atual = d->vetor[i];

        while (atual != NULL){
            No *prox =  atual->prox;

            int pos = hash_com_capacidade(atual->chave, novaCapacidade);
            
            
            atual->prox = novoVetor[pos];
            novoVetor[pos] = atual;

            atual = prox;

        
        
        }

    }

    d->vetor = novoVetor;
    d->m = novaCapacidade;

    return 1;

}





/////////FUNÇÕES PREVISTAS NO .H

int hash(const Dict *d, const char *chave) {
    unsigned long hash = 5381;

    for (size_t i = 0; chave[i] != '\0'; i++) {
        hash = hash * 33 + (unsigned char)chave[i];
    }

    return hash % d->m;
}

Dict *dict_criar(size_t capacidade) {
    if (capacidade == 0) {
        return NULL;
    }

    Dict *d = malloc(sizeof(Dict));

    if (d == NULL) {
        return NULL;
    }

    d->n = 0;
    d->m = capacidade;
    d->vetor = calloc(capacidade, sizeof(No *));

    if (d->vetor == NULL) {
        free(d);
        return NULL;
    }

    return d;
}

int dict_inserir(Dict *d, const char *chave, const Entrada *e) {

    if (d == NULL || chave == NULL || e == NULL) {
        return -1;
    }

    int pos = hash(d, chave);

    No *atual = d->vetor[pos];

    while (atual != NULL) {
        if (strcmp(atual->chave, chave) == 0) {

            char *valor = copiar(e->valor);// Copiar 
            char *sal = copiar(e->sal);
            char *nonce = copiar(e->nonce);

            if ((e->valor != NULL && valor == NULL) ||    //verificar se as cópias foram bem realizadas
                (e->sal != NULL && sal == NULL) ||
                (e->nonce != NULL && nonce == NULL)) {
                free(valor); //Libera a memória se deu errado
                free(sal);
                free(nonce);
                return -1;
            }

            free(atual->ent.valor); //libera os valores de atual,  os quais já foram copiados
            free(atual->ent.sal); // (foram copiados) porque eram valores recebidos da entrada por argv, que não podiam ser modificados e gravados, por isso seu texto foi copiado
            free(atual->ent.nonce); // estão sendo trocados por um comportamento padrão  que seria o do SET. mas será que não deveria retornar erro ao inves disso. 

            atual->ent.safe = e->safe; // agora que os campos estão vazios podemos substituir pelas respectivas cópias, esssas sim podendo ser gravadas e são as atualizadas em relção à versão anterior
            atual->ent.valor = valor;
            atual->ent.sal = sal;
            atual->ent.nonce = nonce;

            return 0; // termina pois ouve substituição
        }

        atual = atual->prox; // segue para ver se algum deles tem a mesma chave do comando
    }

    if (dict_carga(d) + (1.0 / d->m) >= 0.75) {  // Aqui é caso não tenha espaço, se for para substituir sempre terá espaço por isso esse teste fica após a parte de substituição
    int resultado = dict_redimensionar(d);   // Coloquei esse 1 no meio da consição pois a tabela tem que ser redimensionada antes de insrir o elemento, mas ainda considerando o elemento, então o fator correto não é n, mas sim n+1

    if (resultado == 0) {
        return -1;  // Função de redimensionamento falhou
    }

    pos = hash(d, chave);  // O atributo d->vetor de d foi substituido por um novo, assim como o m 
}


    No *novo = calloc(1, sizeof(No)); // Cria o nó para ser incorporado a uma lista em algum balde

    if (novo == NULL) {
        return -1;
    }

    novo->chave = copiar(chave); // De novo a cópia dos valores para lidarmos indiretamente com os parametros argv
    novo->ent.valor = copiar(e->valor);
    novo->ent.sal = copiar(e->sal);
    novo->ent.nonce = copiar(e->nonce);
    novo->ent.safe = e->safe;

    if (novo->chave == NULL || // testando se a substituição ocorreu diretamente
        (e->valor != NULL && novo->ent.valor == NULL) ||
        (e->sal != NULL && novo->ent.sal == NULL) ||
        (e->nonce != NULL && novo->ent.nonce == NULL)) {

        free(novo->chave);
        free(novo->ent.valor); // Se alguma das substituições der errado, descartar novo Nó recém criado e parar a função
        free(novo->ent.sal);
        free(novo->ent.nonce);
        free(novo);

        return -1;
    }

    novo->prox = d->vetor[pos];  // se tudo der certo insere o novo nó no inicio da lista
    d->vetor[pos] = novo;

    d->n++; // 

    return 1;
}

void dict_destruir(Dict *d) {
    if (d == NULL) {
        return;
    }

    for (size_t i = 0; i < d->m; i++) {
        No *atual = d->vetor[i];

        while (atual != NULL) {
            No *aux = atual;
            atual = atual->prox;

            free(aux->ent.valor);
            free(aux->ent.sal);
            free(aux->ent.nonce);
            free(aux->chave);
            free(aux);
        }
    }

    free(d->vetor);
    free(d);
}

const Entrada *dict_buscar(const Dict *d, const char *chave) {
    if (d == NULL || chave == NULL) {
        return NULL;
    }

    int pos = hash(d, chave);
    No *aux = d->vetor[pos];

    while (aux != NULL) {
        if (strcmp(aux->chave, chave) == 0) {
            return &aux->ent;
        }

        aux = aux->prox;
    }

    return NULL;
}

int dict_remover(Dict *d, const char *chave) {
    if (d == NULL || chave == NULL) {
        return 0;
    }

    int pos = hash(d, chave);
    No *aux = d->vetor[pos];
    No *anterior = NULL;

    while (aux != NULL) {
        if (strcmp(aux->chave, chave) == 0) {
            if (anterior == NULL) {
                d->vetor[pos] = aux->prox;
            } else {
                anterior->prox = aux->prox;
            }

            free(aux->ent.valor);
            free(aux->ent.sal);
            free(aux->ent.nonce);
            free(aux->chave);
            free(aux);

            d->n--;

            return 1;
        }

        anterior = aux;
        aux = aux->prox;
    }

    return 0;
}

double dict_carga(const Dict *d) {
    if (d == NULL || d->m == 0) {
        return 0.0;
    }

    return (double)d->n / d->m;
}

void dict_percorrer(const Dict *d,
    void (*visitar)(const char *chave, const Entrada *e, void *ctx),
    void *ctx) {

    if (d == NULL || visitar == NULL) {
        return;
    }

    for (size_t i = 0; i < d->m; i++) {
        No *atual = d->vetor[i];

        while (atual != NULL) {
            visitar(atual->chave, &atual->ent, ctx);
            atual = atual->prox;
        }
    }
}

size_t dict_tamanho(const Dict *d) {
    if (d == NULL) {
        return 0;
    }

    return d->n;
}
