#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lista.h"


/* Guarda uma COPIA do registro Sempre entra no fim da lista. */
int lista_inserir(Lista *l, void *dado)
{
    No *no = malloc(sizeof(No));
    if (no == NULL) {
        fprintf(stderr, "Erro: memoria insuficiente para criar um registro.\n");
        return 0;
    }

    no->dado = malloc(l->tam);
    if (no->dado == NULL) {
        fprintf(stderr, "Erro: memoria insuficiente para armazenar um registro.\n");
        free(no);
        return 0;
    }

    memcpy(no->dado, dado, l->tam);

    no->prox = NULL;
    no->ant = l->fim;  /* liga atras do antigo ultimo; se a lista estava vazia, vira tambem o primeiro */
    if (l->fim) l->fim->prox = no;
    else        l->ini = no;
    l->fim = no;
    return 1;
}

/* Desliga o no dos vizinhos */
void lista_remover(Lista *l, No *no)
{
    if (no->ant) no->ant->prox = no->prox;
    else         l->ini = no->prox;
    if (no->prox) no->prox->ant = no->ant;
    else          l->fim = no->ant;
    free(no->dado);
    free(no);
}

/* Busca linear pelo codigo.  */
No *lista_buscar(Lista *l, int codigo)
{
    No *no = l->ini;
    while (no != NULL) {
        if (*(int *)no->dado == codigo)
            return no;
        no = no->prox;
    }
    return NULL;
}

/* Monta a lista lendo registros de tam bytes ate o arquivo acabar.
   Na primeira execucao o arquivo nao existe e a lista fica vazia. */
int lista_carregar(Lista *l, const char *arquivo, int tam)
{
    FILE *f = fopen(arquivo, "rb");
    void *registro;

    l->ini = l->fim = NULL;
    l->tam = tam;

    if (f == NULL) return 1;               /* na 1a execucao o arquivo nao existe */

    registro = malloc(tam);
    if (registro == NULL) {
        fprintf(stderr, "Erro: memoria insuficiente ao carregar %s.\n", arquivo);
        fclose(f);
        return 0;
    }

    while (fread(registro, tam, 1, f) == 1) {
        if (!lista_inserir(l, registro)) {
            free(registro);
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    free(registro);
    return 1;
}

/* Reescreve o arquivo inteiro com o estado atual da lista. */
void lista_salvar(Lista *l, const char *arquivo)
{
    FILE *f = fopen(arquivo, "wb");
    if (f == NULL) {
        printf("Erro ao salvar %s\n", arquivo);
        return;
    }
    for (No *no = l->ini; no; no = no->prox)
        fwrite(no->dado, l->tam, 1, f);
    fclose(f);
}

/*limpa a lista toda */
void lista_liberar(Lista *l)
{
    No *no = l->ini;
    while (no != NULL) {
        No *prox = no->prox;   /* guarda antes, depois do free nao da mais pra ler */
        free(no->dado);
        free(no);
        no = prox;
    }
    l->ini = l->fim = NULL;
}
