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
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada      */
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
Entrada e1 = {
    .safe = 0,
    .valor = "valor livre",
    .sal = NULL,
    .nonce = NULL
};

dict_inserir(d, "chave2", &e1);

// Segunda entrada: chave1
Entrada e2 = {
    .safe = 0,
    .valor = "93483263b3d1a102519f9d4a3480c8053fcf997843c6a8",
    .sal = "901d8d8aa295faa4ffdb1e5ee5a86d5f",
    .nonce = "32f32549a97a2f3bbd452b099e7a11533d63152df378d687"
};

dict_inserir(d, "chave1", &e2);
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
    


