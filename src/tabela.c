#include <stdio.h>
#include <string.h>
#include "tabela.h"

/* Conta caracteres, nao bytes. Em UTF-8 uma letra acentuada ocupa 2 bytes,
   mas so o primeiro tem cara de comeco de caractere: os de continuacao sao
   10xxxxxx (0x80 a 0xBF). Basta nao contar esses, senao a coluna desalinha. */
static int tam_visual(const char *s)
{
    int n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

/* Celula vazia aparece como "-", pra nao parecer que a coluna quebrou. */
static const char *ou_traco(const char *txt)
{
    return *txt == '\0' ? "-" : txt;
}

/* Imprime o texto ocupando exatamente "larg" caracteres: completa com espaco
   se sobrar, ou corta e poe "..." se nao couber. */
static void celula(const char *txt, int larg)
{
    int n;

    txt = ou_traco(txt);
    n = tam_visual(txt);
    if (n <= larg) {
        printf("%s%*s", txt, larg - n, "");
    } else {
        /* anda ate larg-3 caracteres inteiros (pulando bytes de continuacao) */
        const char *p = txt;
        for (int vistos = 0; *p && vistos < larg - 3; vistos++) {
            p++;
            while (((unsigned char)*p & 0xC0) == 0x80) p++;
        }
        printf("%.*s...", (int)(p - txt), txt);
    }
}

/* Linha de separacao: +------+------+ (cada coluna ganha 2 espacos de folga). */
static void borda(const Tabela *t)
{
    printf("  +");
    for (int i = 0; i < t->ncols; i++) {
        for (int j = 0; j < t->larguras[i] + 2; j++) putchar('-');
        putchar('+');
    }
    putchar('\n');
}

/* Comeca com a largura dos titulos; tab_medir vai aumentando conforme os dados. */
void tab_iniciar(Tabela *t, int ncols, const char *titulos[])
{
    t->ncols = ncols;
    for (int i = 0; i < ncols; i++) {
        t->titulos[i] = titulos[i];
        t->larguras[i] = tam_visual(titulos[i]);
    }
}

/* Olha uma linha e alarga as colunas que forem pequenas pra ela, ate o limite
   de TAB_LARG_MAX. Precisa rodar em todas as linhas antes do cabecalho. */
void tab_medir(Tabela *t, const char *celulas[])
{
    for (int i = 0; i < t->ncols; i++) {
        int n = tam_visual(ou_traco(celulas[i]));
        if (n > TAB_LARG_MAX) n = TAB_LARG_MAX;
        if (n > t->larguras[i]) t->larguras[i] = n;
    }
}

void tab_cabecalho(const Tabela *t)
{
    borda(t);
    printf("  |");
    for (int i = 0; i < t->ncols; i++) {
        printf(" ");
        celula(t->titulos[i], t->larguras[i]);
        printf(" |");
    }
    printf("\n");
    borda(t);
}

void tab_linha(const Tabela *t, const char *celulas[])
{
    printf("  |");
    for (int i = 0; i < t->ncols; i++) {
        printf(" ");
        celula(celulas[i], t->larguras[i]);
        printf(" |");
    }
    printf("\n");
}

/* Fecha a tabela e diz quantas linhas saíram (ou que nao saiu nenhuma). */
void tab_rodape(const Tabela *t, int total)
{
    borda(t);
    if (total == 0) printf("  Nenhum registro encontrado.\n");
    else            printf("  %d registro(s)\n", total);
}
