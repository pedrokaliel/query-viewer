#ifndef TABELA_H
#define TABELA_H

/* Desenha tabelas no terminal usando so ASCII (+ - |), que aparece certo ate
   no cmd do Windows. Uso: tab_iniciar, tab_medir em cada linha (1a passada),
   tab_cabecalho, tab_linha em cada linha (2a passada) e tab_rodape. */

#define TAB_MAX_COLS 6
#define TAB_LARG_MAX 30          /* texto maior que isso e cortado com "..." */

typedef struct {
    int ncols;
    const char *titulos[TAB_MAX_COLS];
    int larguras[TAB_MAX_COLS];  /* largura de cada coluna, em caracteres */
} Tabela;

void tab_iniciar(Tabela *t, int ncols, const char *titulos[]);
void tab_medir(Tabela *t, const char *celulas[]);       /* aumenta a largura se precisar */
void tab_cabecalho(const Tabela *t);
void tab_linha(const Tabela *t, const char *celulas[]);
void tab_rodape(const Tabela *t, int total);

#endif
