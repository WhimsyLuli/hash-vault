/* segredo.c: senha, Argon2id e XChaCha20-Poly1305 (etapa 3).
 *
 * Adaptado de apoio/senha.c, apoio/aleatorio.c, apoio/hex.c e
 * apoio/cripto.c. Parâmetros do enunciado:
 *   Argon2id, 19456 blocos de 1 KiB, 2 passadas, 1 faixa, chave de 32 B;
 *   sal de 16 B e nonce de 24 B novos (getrandom) a cada cifragem;
 *   XChaCha20-Poly1305 com a chave do cofre como dado associado;
 *   valor = hex(cifrado || tag de 16 B).
 * Teste com:  make etapa3
 */
#define _DEFAULT_SOURCE        /* getrandom, termios e isatty */
#include "segredo.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>
#include "monocypher.h"

#define TAM_SAL   16
#define TAM_NONCE 24
#define TAM_TAG   16
#define TAM_CHAVE 32

/* ------------------------------------------------------------------ */
/* Auxiliares                                                          */

/* Enche buf com n bytes imprevisíveis do kernel; 0 ok, -1 erro. */
static int bytes_aleatorios(uint8_t *buf, size_t n) {
    size_t lidos = 0;
    while (lidos < n) {               /* getrandom pode entregar menos */
        ssize_t r = getrandom(buf + lidos, n - lidos, 0);
        if (r < 0) return -1;
        lidos += (size_t)r;
    }
    return 0;
}

/* saida precisa de 2n + 1 posições. */
static void para_hex(const uint8_t *b, size_t n, char *saida) {
    const char dig[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        saida[2 * i]     = dig[b[i] >> 4];
        saida[2 * i + 1] = dig[b[i] & 0x0f];
    }
    saida[2 * n] = '\0';
}

static int valor_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;                        /* maiúscula também é erro */
}

/* Lê exatamente n bytes de s (2n dígitos); 0 ok, -1 erro. */
static int de_hex(const char *s, uint8_t *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int alto = valor_hex(s[2 * i]);
        int baixo = alto < 0 ? -1 : valor_hex(s[2 * i + 1]);
        if (baixo < 0) return -1;
        b[i] = (uint8_t)(alto << 4 | baixo);
    }
    return s[2 * n] == '\0' ? 0 : -1;
}

/* Senha + sal -> chave de 32 bytes (Argon2id). 0 ok, -1 sem memória. */
static int derivar_chave(const char *senha, const uint8_t sal[TAM_SAL],
                         uint8_t chave[TAM_CHAVE]) {
    crypto_argon2_config cfg = {
        .algorithm = CRYPTO_ARGON2_ID,
        .nb_blocks = 19456,           /* 19 MiB, em blocos de 1 KiB */
        .nb_passes = 2,
        .nb_lanes  = 1,
    };
    crypto_argon2_inputs ent = {
        .pass      = (const uint8_t *)senha,
        .pass_size = (uint32_t)strlen(senha),
        .salt      = sal,
        .salt_size = TAM_SAL,
    };
    size_t tam_area = (size_t)cfg.nb_blocks * 1024;
    void *area = malloc(tam_area);    /* 19 MiB: no heap, não na pilha */
    if (area == NULL) return -1;
    crypto_argon2(chave, TAM_CHAVE, area, cfg, ent, crypto_argon2_no_extras);
    crypto_wipe(area, tam_area);      /* a área guarda estado da senha */
    free(area);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Funções de segredo.h                                                */

int segredo_ler_senha(char *senha, size_t tam) {
    if (senha == NULL || tam == 0) return -1;

    fputs("senha: ", stderr);
    fflush(stderr);

    struct termios antes, sem_eco;
    int tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &antes) == 0;
    if (tty) {
        sem_eco = antes;
        sem_eco.c_lflag &= ~(tcflag_t)ECHO;          /* desliga o eco */
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &sem_eco);
    }
    char *ok = fgets(senha, (int)tam, stdin);
    if (tty) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &antes);  /* religa */
        fputc('\n', stderr);          /* o Enter não apareceu na tela */
    }
    if (ok == NULL) {
        crypto_wipe(senha, tam);
        return -1;
    }
    senha[strcspn(senha, "\r\n")] = '\0';
    return 0;
}

int segredo_cifrar(const char *senha, const char *chave,
                   const char *claro, Entrada *e) {
    if (senha == NULL || chave == NULL || claro == NULL || e == NULL)
        return -1;

    size_t n = strlen(claro);
    uint8_t sal[TAM_SAL], nonce[TAM_NONCE], k[TAM_CHAVE];
    uint8_t *cif   = malloc(n + TAM_TAG);            /* cifrado || tag */
    char *hex_sal   = malloc(2 * TAM_SAL + 1);
    char *hex_nonce = malloc(2 * TAM_NONCE + 1);
    char *hex_valor = malloc(2 * (n + TAM_TAG) + 1);
    int r = -1;

    if (cif == NULL || hex_sal == NULL || hex_nonce == NULL
        || hex_valor == NULL)
        goto fim;
    /* sal e nonce novos a CADA cifragem, inclusive no --set */
    if (bytes_aleatorios(sal, TAM_SAL) != 0
        || bytes_aleatorios(nonce, TAM_NONCE) != 0
        || derivar_chave(senha, sal, k) != 0)
        goto fim;

    crypto_aead_lock(cif, cif + n, k, nonce,
                     (const uint8_t *)chave, strlen(chave),
                     (const uint8_t *)claro, n);

    para_hex(sal, TAM_SAL, hex_sal);
    para_hex(nonce, TAM_NONCE, hex_nonce);
    para_hex(cif, n + TAM_TAG, hex_valor);

    e->safe  = 1;
    e->sal   = hex_sal;
    e->nonce = hex_nonce;
    e->valor = hex_valor;
    hex_sal = hex_nonce = hex_valor = NULL;          /* agora são de e */
    r = 0;

fim:
    crypto_wipe(k, sizeof k);
    free(cif);                        /* só tem cifrado: não é segredo */
    free(hex_sal);
    free(hex_nonce);
    free(hex_valor);
    return r;
}

char *segredo_decifrar(const char *senha, const char *chave,
                       const Entrada *e) {
    if (senha == NULL || chave == NULL || e == NULL || !e->safe
        || e->sal == NULL || e->nonce == NULL || e->valor == NULL)
        return NULL;

    size_t dig = strlen(e->valor);
    if (dig % 2 != 0 || dig < 2 * TAM_TAG) return NULL;
    size_t n = dig / 2 - TAM_TAG;                    /* bytes do texto */

    uint8_t sal[TAM_SAL], nonce[TAM_NONCE], k[TAM_CHAVE];
    uint8_t *cif = malloc(n + TAM_TAG);
    char *claro = malloc(n + 1);
    int ok = 0;

    if (cif == NULL || claro == NULL) goto fim;
    if (de_hex(e->sal, sal, TAM_SAL) != 0
        || de_hex(e->nonce, nonce, TAM_NONCE) != 0
        || de_hex(e->valor, cif, n + TAM_TAG) != 0)
        goto fim;
    if (derivar_chave(senha, sal, k) != 0) goto fim;

    /* 0 só se a tag confere: senha certa, nada mexido e mesma chave */
    if (crypto_aead_unlock((uint8_t *)claro, cif + n, k, nonce,
                           (const uint8_t *)chave, strlen(chave),
                           cif, n) == 0) {
        claro[n] = '\0';
        ok = 1;
    }

fim:
    crypto_wipe(k, sizeof k);
    free(cif);
    if (!ok && claro != NULL) {
        crypto_wipe(claro, n + 1);
        free(claro);
        claro = NULL;
    }
    return claro;
}
