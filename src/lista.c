#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lista.h"


/* Guarda uma COPIA do registro (tam bytes), entao da pra passar variavel
   local sem medo. Sempre entra no fim da lista. */
void lista_inserir(Lista *l, void *dado)
{
    No *no = malloc(sizeof(No));
    no->dado = malloc(l->tam);
    memcpy(no->dado, dado, l->tam);

    no->prox = NULL;
    no->ant = l->fim;  /* liga atras do antigo ultimo; se a lista estava vazia, vira tambem o primeiro */
    if (l->fim) l->fim->prox = no;
    else        l->ini = no;
    l->fim = no;
}

/* Desliga o no dos vizinhos (ajustando ini/fim se for uma ponta) e libera
   os dois blocos: a copia do registro e o proprio no. */
void lista_remover(Lista *l, No *no)
{
    if (no->ant) no->ant->prox = no->prox;
    else         l->ini = no->prox;
    if (no->prox) no->prox->ant = no->ant;
    else          l->fim = no->ant;
    free(no->dado);
    free(no);
}

/* Busca linear pelo codigo. Funciona pra qualquer struct porque o codigo
   e sempre o primeiro campo, entao da pra ler como int direto. */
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
void lista_carregar(Lista *l, const char *arquivo, int tam)
{
    FILE *f = fopen(arquivo, "rb");
    void *registro = malloc(tam);

    l->ini = l->fim = NULL;
    l->tam = tam;
    
    if (f != NULL) {                       /* na 1a execucao o arquivo nao existe */
        while (fread(registro, tam, 1, f) == 1)
            lista_inserir(l, registro);
        fclose(f);
    }
    free(registro);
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

/* Devolve toda a memoria da lista: pra cada no, a copia do registro e o
   proprio no. So e chamada no fim do programa, depois de salvar. */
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
