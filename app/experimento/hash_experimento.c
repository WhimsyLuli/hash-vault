/* hash_experimento.c: compara funções hash nas chaves do grupo
 * (métricas do simulador de cenarios.html). Não faz parte do cofre.
 *
 *   gcc -Wall -Wextra -std=c11 -O2 experimento/hash_experimento.c -o hexp
 *   ./hexp
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t (*FuncHash)(const char *);

static uint64_t h_soma(const char *s) {          /* soma dos bytes */
    uint64_t h = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) h += *p;
    return h;
}
static uint64_t h_djb2(const char *s) {          /* h * 33 + c */
    uint64_t h = 5381;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        h = h * 33 + *p;
    return h;
}
static uint64_t h_fnv1a(const char *s) {         /* FNV-1a 64 bits */
    uint64_t h = 14695981039346656037ULL;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= *p;
        h *= 1099511628211ULL;
    }
    return h;
}

/* chaves de serviços, como o grupo usaria o cofre */
static const char *servicos[] = {
    "email", "email2", "gmail", "outlook", "hotmail", "yahoo", "icloud",
    "banco", "banco do brasil", "caixa", "nubank", "inter", "itau",
    "bradesco", "santander", "c6", "picpay", "mercado pago", "paypal",
    "wifi", "wifi casa", "wifi imd", "roteador", "sigaa", "suap", "moodle",
    "github", "gitlab", "bitbucket", "aws", "gcp", "azure", "heroku",
    "netflix", "spotify", "prime video", "disney+", "max", "youtube",
    "instagram", "facebook", "twitter", "linkedin", "discord", "slack",
    "whatsapp", "telegram", "steam", "epic games", "playstation", "xbox",
    "conta do banco", "cartao credito", "pin celular", "ssh servidor",
    "vpn ufrn", "chave api", "token deploy", "login", "citacao",
};

static char **gerar(const char *prefixo, int de, int ate) {
    int n = ate - de + 1;
    char **v = malloc((size_t)n * sizeof *v);
    for (int i = 0; i < n; i++) {
        v[i] = malloc(32);
        snprintf(v[i], 32, "%s%d", prefixo, de + i);
    }
    return v;
}

static void medir(const char *nome_f, FuncHash f, char **ch, size_t n,
                  size_t m) {
    size_t *tam = calloc(m, sizeof *tam);
    for (size_t i = 0; i < n; i++) tam[f(ch[i]) % m]++;
    size_t maior = 0, vazios = 0;
    double soma_cmp = 0;
    for (size_t b = 0; b < m; b++) {
        if (tam[b] == 0) vazios++;
        if (tam[b] > maior) maior = tam[b];
        /* achar o k-ésimo da lista custa k comparações */
        soma_cmp += (double)tam[b] * (double)(tam[b] + 1) / 2.0;
    }
    double cmp = soma_cmp / (double)n;
    double unif = 1.0 + (double)(n - 1) / (2.0 * (double)m);
    size_t colisoes = n - (m - vazios);   /* chaves além da 1ª do balde */
    printf("| %-9s | %5zu | %5zu | %5.2f | %6.2f | %5.2f | %6zu | %8zu | %7zu |\n",
           nome_f, n, m, (double)n / (double)m, cmp, cmp / unif, maior,
           colisoes, vazios);
    free(tam);
}

static void conjunto(const char *titulo, char **ch, size_t n, size_t m) {
    printf("\n%s\n\n", titulo);
    printf("| função    |     n |     m |   α   | cmp/busca | razão unif. | maior balde | colisões | vazios |\n");
    printf("|---|---:|---:|---:|---:|---:|---:|---:|---:|\n");
    medir("soma", h_soma, ch, n, m);
    medir("djb2", h_djb2, ch, n, m);
    medir("FNV-1a", h_fnv1a, ch, n, m);
}

int main(void) {
    size_t ns = sizeof servicos / sizeof *servicos;
    conjunto("A) nomes de serviços (m final do cofre, α ≤ 0,75)",
             (char **)servicos, ns, 128);
    conjunto("A') nomes de serviços com m = 64 (α ≈ 0,94)",
             (char **)servicos, ns, 64);

    char **k = gerar("k", 1, 300);
    conjunto("B) k1..k300 (teste de volume da etapa 2), m = 512", k, 300, 512);

    char **c = gerar("chave", 0, 1999);
    conjunto("C) chave0..chave1999 (2000 chaves, como no teste da etapa 1), m = 4096",
             c, 2000, 4096);
    conjunto("C') as mesmas 2000 chaves com m = 2048 (α ≈ 0,98)", c, 2000, 2048);

    for (int i = 0; i < 300; i++) free(k[i]);
    for (int i = 0; i < 2000; i++) free(c[i]);
    free(k); free(c);
    return 0;
}
