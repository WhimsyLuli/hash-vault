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

#define ARQUIVO "safe.json"

enum {
    OK           = 0,   /* deu certo                                  */
    ERRO_USO     = 1,   /* operação desconhecida, argumentos errados  */
    ERRO_CHAVE   = 2,   /* --add de chave que existe; demais, ausente */
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada .     */
    ERRO_ARQUIVO = 4    /* safe.json fora do formato                  */
};

size_t dict_capacidade(const Dict *d); //FUNÇÃO USADA PARA TESTE QUE DEVE SER APAGADA QUANDO FOR POSSIVEL SALVAR A TABELA HASH NO JASON


void visitar(const char *chave, const Entrada *e, void *ctx){
    (void)ctx; //NÃO SEI PARA QUE USAR ISSO AINDA
    
    printf("\n\n______________________________________________________________________");
    printf("\n%s:\n", chave);
    printf("______________________________________________________________________");
       

    printf("\nNONCE: %s \nSAFE: %d \nSAL: %s \nVALOR: %s \n ", e->nonce, e->safe, e->sal, e->valor );
    
}


    

   int main(int argc, char **argv) {
    /* TODO, nesta ordem:
       1. Interprete argv. Argumento a mais ou a menos: ERRO_USO.
       2. Crie o Dict e carregue o ARQUIVO (arquivo_carregar).
       3. Confira se a chave existe (ou não, no --add).
       4. Se a entrada é segura (ou é --add --safe), peça a senha
          (segredo_ler_senha) e decifre antes de mexer.
       5. Faça a operação no Dict; grave o arquivo se algo mudou.
       6. Imprima a resposta, apague a senha (crypto_wipe) e libere
          tudo antes de sair. 
    */
    (void)argc;
    (void)argv;

    


    ///////////////////////////CRIANDO TABELA PARA TESTES
    
    Dict *d = dict_criar(4);

if (d == NULL) {
    fprintf(stderr, "Erro ao criar dicionario\n");
    return 1;
}

// Primeira entrada: chave2
Entrada e = {
    .safe = 0,
    .valor = "valor livre",
    .sal = NULL,
    .nonce = NULL
};

dict_inserir(d, "chave1", &e);
dict_inserir(d, "chave2", &e);
dict_inserir(d, "chave3", &e);
dict_inserir(d, "chave4", &e);
dict_inserir(d, "chave5", &e);
dict_inserir(d, "chave6", &e);
dict_inserir(d, "chave7", &e);
dict_inserir(d, "chave8", &e);
dict_inserir(d, "chave9", &e);
dict_inserir(d, "chave10", &e);
dict_inserir(d, "chave11", &e);
dict_inserir(d, "chave12", &e);
dict_inserir(d, "chave13", &e);
dict_inserir(d, "chave14", &e);
dict_inserir(d, "chave15", &e);
dict_inserir(d, "chave16", &e);
dict_inserir(d, "chave17", &e);
dict_inserir(d, "chave18", &e);
dict_inserir(d, "chave19", &e);
dict_inserir(d, "chave20", &e);
dict_inserir(d, "chave21", &e);
dict_inserir(d, "chave22", &e);
dict_inserir(d, "chave23", &e);

////////////////////////////////////CRIANDO TABELA PARA TESTES

    if (d == NULL) {
        fprintf(stderr, "Erro ao criar dicionario\n");
        return 1;
    }// isso está aqui temporariamente por conta do exemplo 

    fprintf(stderr, "\n========================================\n");
fprintf(stderr, "       TABELA HASH ANTES DAS OPERAÇÕES\n");
fprintf(stderr, "========================================\n");
fprintf(stderr, "Quantidade de baldes: %zu\n", dict_capacidade(d));
fprintf(stderr, "Quantidade de elementos: %zu\n", dict_tamanho(d));
fprintf(stderr, "----------------------------------------\n");

dict_percorrer(d, visitar, NULL);

fprintf(stderr, "========================================\n");
fprintf(stderr, "OPERAÇÕES:\n");
fprintf(stderr, "========================================\n");

    if (strcmp(argv[1], "--get") == 0) {
        const Entrada *entradaBuscada;
        entradaBuscada = dict_buscar(d,argv[2]);
        if(entradaBuscada == NULL){
            printf("não foi encontrado");
        }
        fprintf(stderr, "Busca realizada\n");
        printf("SENHA da chave %s: %s", argv[2], entradaBuscada->valor);

    }

    if (strcmp(argv[1], "--add") == 0) {
        Entrada entradaNova = {0};
        entradaNova.safe = 0;
        entradaNova.sal = NULL;
        entradaNova.nonce = NULL;
        entradaNova.valor = argv[3];

        int x = dict_inserir(d,argv[2], &entradaNova );

        if (x == 1) {
            fprintf(stderr, "Entrada inserida\n");
        } else if (x == 0) {
            fprintf(stderr, "Chave ja existente\n");
        } else {
            fprintf(stderr, "Erro na insercao\n");
        }
    }

    if (strcmp(argv[1], "--set") == 0) {
        int x = dict_remover(d, argv[2]);

        Entrada entradaNova = {0};
        entradaNova.safe = 0;
        entradaNova.sal = NULL;
        entradaNova.nonce = NULL;
        entradaNova.valor = argv[3];

        int y = dict_inserir(d,argv[2], &entradaNova );

        if (x == 1 && y ==1) {
            fprintf(stderr, "Entrada atualizada\n");
        } else{
            fprintf(stderr, "falha na atualização\n");
        }// Possivel vários casos de falha além desse.

    }


    if (strcmp(argv[1], "--remove") == 0) {
        int x = dict_remover(d, argv[2]);
        
        if (x == 1) {
            fprintf(stderr, "Entrada removida\n");
        } else{
            fprintf(stderr, "Chave ou dicionário inválidos\n");
        } 
    }

    if (strcmp(argv[1], "--distribuicao") == 0){
        teste_distribuicao_baldes(d);

    }


fprintf(stderr, "\n========================================\n");
fprintf(stderr, "       TABELA HASH APÓS AS OPERAÇÕES\n");
fprintf(stderr, "========================================\n");
fprintf(stderr, "Quantidade de baldes: %zu\n", dict_capacidade(d));
fprintf(stderr, "Quantidade de elementos: %zu\n", dict_tamanho(d));
fprintf(stderr, "----------------------------------------\n");

dict_percorrer(d, visitar, NULL);

fprintf(stderr, "========================================\n");

dict_destruir(d);
    return OK;
}
    


