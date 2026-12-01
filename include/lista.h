#ifndef LISTA_H
#define LISTA_H

typedef struct No{
    void *dado;
    struct No *ant, *prox;
} No;

typedef struct {
    No *ini, *fim;
    int tam;
} Lista;

void lista_carregar(Lista *l, const char *arquivo, int tam);
void lista_salvar(Lista *l, const char *arquivo);
void lista_inserir(Lista *l, void *dado);
void lista_remover(Lista *l, No *no);
No *lista_buscar(Lista *l, int codigo);
void lista_liberar(Lista *l);

#endif