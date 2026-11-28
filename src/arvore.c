#include <stdlib.h>
#include <string.h>
#include "arvore.h"

/* Insercao recursiva de arvore binaria de busca. Menor vai pra esquerda,
   maior ou igual pra direita. Guarda so ponteiros, nao copia nada. */
NoArvore *arvore_inserir(NoArvore *raiz, const char *chave, void *dado)
{
    if (raiz == NULL) {
        raiz = malloc(sizeof(NoArvore));
        raiz->chave = chave;
        raiz->dado = dado;
        raiz->esq = raiz->dir = NULL;
    } else if (strcmp(chave, raiz->chave) < 0) {
        raiz->esq = arvore_inserir(raiz->esq, chave, dado);
    } else {
        raiz->dir = arvore_inserir(raiz->dir, chave, dado);
    }
    return raiz;
}

/* Percurso em ordem (esq, no, dir): visita os nos em ordem alfabetica
   e chama o callback em cada registro. */
void arvore_percorrer(NoArvore *raiz, void (*mostrar)(void *))
{
    if (raiz == NULL) return;
    arvore_percorrer(raiz->esq, mostrar);
    mostrar(raiz->dado);
    arvore_percorrer(raiz->dir, mostrar);
}

/* Libera so os nos da arvore. Os registros continuam na lista. */
void arvore_liberar(NoArvore *raiz)
{
    if (raiz == NULL) return;
    arvore_liberar(raiz->esq);
    arvore_liberar(raiz->dir);
    free(raiz);
}
