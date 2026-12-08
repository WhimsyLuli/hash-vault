/* arquivo.c: leitor e escritor do safe.json (etapa 2).
 *
 * Formato no enunciado; peças prontas para adaptar em apoio/arquivo.c,
 * apoio/leitor.c e apoio/hex.c. Teste com:  make etapa2
 */
#include "arquivo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>

/*Funções auxiliares que não estão no cabeçalho*/
/*Leitor pronto do leitor.c para auxiliar na ultima analise do arquivo*/
typedef struct { const char *p; } Leitor;

static void pular_espacos(Leitor *l) {
    while (*l->p == ' ' || *l->p == '\n' || *l->p == '\r'
           || *l->p == '\t')
        l->p++;
}

/* Consome o caractere c (depois de espaços); 1 se achou. */
static int esperar(Leitor *l, char c) {
    pular_espacos(l);

    if (*l->p != c) return 0;

    l->p++;
    return 1;
}

/* Confere se s é hexadecimal minúsculo. Com tam > 0, exige exatamente
   tam dígitos (sal: 32, nonce: 48). Com tam == 0 (valor cifrado),
   exige número par de dígitos e pelo menos 32 (a tag de 16 bytes). */
static int hex_valido(const char *s, size_t tam) {
    if (s == NULL) return 0;
    size_t n = 0;
    for (; s[n] != '\0'; n++) {
        if (!((s[n] >= '0' && s[n] <= '9') || (s[n] >= 'a' && s[n] <= 'f')))
            return 0;
    }
    if (tam > 0) return n == tam;
    return n % 2 == 0 && n >= 32;
}

// leitor de booleano(analisa se safe é true, ou false ou é invalido).
static int ler_bool(Leitor *l, int *ebool) {
    pular_espacos(l);

    if(strncmp(l->p, "true", 4) == 0  && ((l->p[4] == ' ') || (l->p[4] == '\n') ||
    (l->p[4] == '\r') || (l->p[4] == '\t') || (l->p[4] == ',') || (l->p[4] == '}') || (l->p[4] == '\0'))) {
        *ebool = 1;
        l->p += 4;

        return 1;
    } else if(strncmp(l->p, "false", 5) == 0  && ((l->p[5] == ' ') || (l->p[5] == '\n') ||
    (l->p[5] == '\r') || (l->p[5] == '\t') || (l->p[5] == ',') || (l->p[5] == '}') || (l->p[5] == '\0'))) {
        *ebool = 0;
        l->p += 5;

        return 1;
    }

    return 0;
}

// #trecho: ler_string
/* Lê "texto" com \" e \\*/
static char *ler_string(Leitor *l) {
    if (!esperar(l, '"')) return NULL;

    size_t cap = 16, n = 0;
    char *s = malloc(cap);

    if(s == NULL) return NULL;

    while (s != NULL) {
        char c = *l->p;

        if (c == '\0') break;            /* acabou sem fechar */
        if (c == '\n' || c == '\t') {
            free(s);

            return NULL;
        }
        l->p++;

        if (c == '"') {                  /* a aspa final */
            s[n] = '\0';
            return s;
        }

        if (c == '\\') {
            c = *l->p;
            if (c != '"' && c != '\\') break;  /* inválido */
            l->p++;
        }
        if (n + 1 == cap) {              /* falta espaço */
            char *maior = realloc(s, cap *= 2);
            if (maior == NULL) break;
            s = maior;
        }
        s[n++] = c;
    }
    free(s);
    return NULL;
}

//Ler a dict da chave
static int ler_dict(Leitor *l, Entrada *e) {
    if(!esperar(l, '{')) return -1;

    pular_espacos(l);

    Entrada aux = *e;
    aux.safe = -1;
    aux.valor = NULL;
    aux.sal = NULL;
    aux.nonce = NULL;
    int count = 0;

    while(1) {
        char *comand = ler_string(l);

        if(comand == NULL) {
            free(comand);
            free(aux.valor);
            free(aux.sal);
            free(aux.nonce);
            return -1;
        }

        if(!esperar(l, ':')) {
            free(comand);
            free(aux.valor);
            free(aux.sal);
            free(aux.nonce);
            return -1;
        }

        pular_espacos(l);

        if(strcmp(comand, "safe") == 0 && count == 0) {
            if(!ler_bool(l, &aux.safe)) {
                free(comand);
                free(aux.valor);
                free(aux.sal);
                free(aux.nonce);
                return -1;
            }

            count = 1;
        } else if(strcmp(comand, "sal") == 0 && aux.sal == NULL) {
            aux.sal = ler_string(l);

            if(aux.sal == NULL) {
                free(comand);
                free(aux.valor);
                free(aux.sal);
                free(aux.nonce);
                return -1;
            }
        } else if(strcmp(comand, "nonce") == 0 && aux.nonce == NULL) {
            aux.nonce = ler_string(l);

            if(aux.nonce == NULL) {
                free(comand);
                free(aux.valor);
                free(aux.sal);
                free(aux.nonce);
                return -1;
            }
        } else if(strcmp(comand, "valor") == 0 && aux.valor == NULL) {
            aux.valor = ler_string(l);

            if(aux.valor == NULL) {
                free(comand);
                free(aux.valor);
                free(aux.sal);
                free(aux.nonce);
                return -1;
            }
        } else {
            free(comand);
            free(aux.valor);
            free(aux.sal);
            free(aux.nonce);
            return -1;
        }

        free(comand);
        pular_espacos(l);

        if(*l->p == ',') {
            l->p++;
            continue;
        } else if(*l->p == '}') {
            l->p++;
            break;
        } else {
            free(aux.valor);
            free(aux.sal);
            free(aux.nonce);
            return -1;
        }
    }

    if(aux.safe == -1) {
        free(aux.valor);
        free(aux.sal);
        free(aux.nonce);
        return -1;
    }

    if(aux.safe == 1 && (!hex_valido(aux.sal, 32) || !hex_valido(aux.nonce, 48)
                         || !hex_valido(aux.valor, 0))) {
        free(aux.valor);
        free(aux.sal);
        free(aux.nonce);

        return -1;
    } else if(aux.safe == 0 && (aux.nonce != NULL || aux.sal != NULL || aux.valor == NULL)) {
        free(aux.valor);
        free(aux.sal);
        free(aux.nonce);

        return -1;
    } else {
        e->safe = aux.safe;
        e->valor = aux.valor;
        e->sal = aux.sal;
        e->nonce = aux.nonce;
    }

    return 0;
}

//Ler todas as chaves e lidar com a continuidade
static int ler_cofre(Leitor *l, Dict *d) {
    Entrada e;
    e.safe = -1;
    e.valor = NULL;
    e.sal = NULL;
    e.nonce = NULL;
    int sinal;
    char *guard = NULL;
    
    if(!esperar(l, '{')) return -1; //primeira chave
    pular_espacos(l);
    if(*l->p == '}') {
        l->p++;

        return 0; //arquivo vazio -> sucesso(cenario esperado)
    } else {
        while(1) {
            guard = ler_string(l);

            if(guard == NULL) {
                free(guard);
                return -1;
            }

            if(!esperar(l, ':')) {
                free(guard);
                return -1;
            }
            pular_espacos(l);
            sinal = ler_dict(l, &e);

            if(sinal == -1) {
                free(guard);
                return -1;
            }

            sinal = dict_inserir(d, guard, &e);

            /* -1: sem memória; 0: a chave já tinha aparecido no arquivo */
            if(sinal <= 0) {
                free(guard);
                free(e.nonce);
                e.safe = 0;
                free(e.sal);
                free(e.valor);

                return -1;
            }

            free(guard);
            free(e.nonce);
            e.safe = 0;
            free(e.sal);
            free(e.valor);
            
            pular_espacos(l);

            if(*l->p == ',') {
                l->p++;
                continue;
            } else if(*l->p == '}') {
                l->p++;
                break;
            } else {
                return -1;
            }
        }

        return 0;
    }
}

//Metodo de carregamento do cabeçalho:
int arquivo_carregar(const char *nome, Dict *d) {
    //Verificação de existencia
    if(nome == NULL || nome[0] == '\0' || d == NULL) {
        return -1;
    }

    FILE *f = fopen(nome, "rb");

    if (f == NULL) {
        if (errno == ENOENT) {
            return 0;
        } else {
            return -1;
        }
    }

    //Verificação e registro/carregamento do espaço que o arquivo demanda
    char *analisa = NULL;
    long n;
    if(fseek(f, 0, SEEK_END) == 0  && (n = ftell(f)) >= 0) {
        rewind(f);

        analisa = malloc((size_t)n + 1);

        /*Caso "analisa" seja diferente de NULL(sendo 'não-NULL'/foi alocado isso já vale), leia 1 byte de cada vez de f
        e armazene em "analisa", repita isso (size_t)n vezes*/
        size_t re = analisa ? fread(analisa, 1, (size_t)n, f) : 0;

        if (analisa != NULL && re == (size_t)n) {
            analisa[n] = '\0';
        } else {
            free(analisa);
            fclose(f);

            return -1;
        } 
    } else {
            free(analisa);
            fclose(f);

            return -1;
    }

    //Verificação para ver se o arquivo respeita a escrita de json
    Leitor l = { analisa }; //l.p(ponteiro do leitor) agora está direcionado para onde o texto está.
    if(ler_cofre(&l, d) == -1) {
        fclose(f);
        free(analisa);
        return -1;
    }
    pular_espacos(&l);

    if(*l.p == '\0') {

    fclose(f);
    free(analisa);
    return 0;
    }

    fclose(f);
    free(analisa);
    return -1;
}

/*Funções auxiliares e a struct de ctx que não estão no cabeçalho*/
typedef struct {
    FILE *f;
    int erro;
    int primeira;
} Ctx;

static void escrever_string(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s != '\0'; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        fputc(*s, f);
    }
    fputc('"', f);
}

static void visitar(const char *chave, const Entrada *e, void *ctx) {
    Ctx *c = (Ctx *)ctx;

    if(!c->primeira) fputs(",\n", c->f);
    c->primeira = 0;

    fputs("  ", c->f);
    escrever_string(c->f, chave);
    fputs(": {\n    \"safe\": ", c->f);
    fputs(e->safe ? "true" : "false", c->f);

    if(e->safe) {
        fputs(",\n    \"sal\": ", c->f);
        escrever_string(c->f, e->sal);

        fputs(",\n    \"nonce\": ", c->f);
        escrever_string(c->f, e->nonce);

        fputs(",\n    \"valor\": ", c->f);
        escrever_string(c->f, e->valor);
    } else {
        fputs(",\n    \"valor\": ", c->f);
        escrever_string(c->f, e->valor);
    }
    fputs("\n  }", c->f);
}

//Metodo de carregamento do cabeçalho:
//Carregar o todas as chaves no momento no arquivo "*nome", independente de safe:true ou false
int arquivo_salvar(const char *nome, const Dict *d) {
    if(nome == NULL || nome[0] == '\0' || d == NULL) {
        return -1;
    }

    Ctx ctx;
    char tmp[256];

    /*põe o nome do vetor tmp, usando seu tamanho como limitador do buffer,
    no fim desse s, ficando: "nome.tmp"*/
    snprintf(tmp, sizeof tmp, "%s.tmp", nome);

    FILE *f = fopen(tmp, "wb");

    if (f == NULL) { perror(tmp); return -1; }

    ctx.f = f;
    ctx.erro = 0;
    ctx.primeira = 1;

    fputs("{\n", ctx.f);
    dict_percorrer(d, visitar, &ctx);
    fputs("\n}\n", ctx.f);

    ctx.erro = ferror(f);

    if (fclose(f) != 0 || ctx.erro) { remove(tmp); return -1; }
    if (rename(tmp, nome) != 0) { perror("rename"); remove(tmp); return -1; }

    return 0;
}
