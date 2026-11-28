#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tipo_pet.h"
#include "pet.h"

/* Grava um par campo/valor na struct. Devolve 0 se o campo nao existe.
   "nome" e "descricao" sao sinonimos. */
static int preencher(TipoPet *t, const char *campo, const char *valor)
{
    if      (strcmp(campo, "codigo") == 0)    t->codigo = atoi(valor);
    else if (strcmp(campo, "descricao") == 0 ||
             strcmp(campo, "nome") == 0)      strncpy(t->descricao, valor, sizeof(t->descricao) - 1);
    else return 0;
    return 1;
}

/* Devolve a mensagem de erro, ou NULL se o registro esta ok. */
static const char *validar(TipoPet *t)
{
    if (t->codigo <= 0 || t->descricao[0] == '\0')
        return "campos obrigatorios: codigo, descricao";
    return NULL;
}


/* Monta o registro zerado, valida, checa codigo duplicado e so entao insere. */
static void inserir(Comando *c, Lista *tipos)
{
    TipoPet t = {0};
    const char *erro;

    for (int i = 0; i < c->qtd; i++) {
        if (!preencher(&t, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' nao existe.\n", c->campos[i]);
            return;
        }
    }
    erro = validar(&t);
    if (erro == NULL && lista_buscar(tipos, t.codigo) != NULL)
        erro = "ja existe tipo com esse codigo";
    if (erro != NULL) {
        printf("  Erro: %s.\n", erro);
        return;
    }
    lista_inserir(tipos, &t);
    printf("  Tipo de pet inserido.\n");
}

/* Altera uma copia e so grava no original se tudo passar (tudo ou nada).
   O codigo e a chave, por isso nao pode ser alterado. */
static void alterar(Comando *c, Lista *tipos)
{
    No *no = lista_buscar(tipos, c->where_codigo);
    TipoPet novo;
    const char *erro;

    if (no == NULL) {
        printf("  Erro: tipo nao encontrado.\n");
        return;
    }
    novo = *(TipoPet *)no->dado;

    for (int i = 0; i < c->qtd; i++) {
        if (strcmp(c->campos[i], "codigo") == 0 || !preencher(&novo, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' invalido ou nao pode ser alterado.\n", c->campos[i]);
            return;
        }
    }

    erro = validar(&novo);

    if (erro != NULL) {
        printf("  Erro: %s.\n", erro);
        return;
    }
    *(TipoPet *)no->dado = novo;
    printf("  Tipo de pet alterado.\n");
}

/* Bloqueia a remocao se algum pet ainda usa esse tipo. */
static void remover(Comando *c, Lista *tipos, Lista *pets)
{
    No *no = lista_buscar(tipos, c->where_codigo);

    if (no == NULL) {
        printf("  Erro: tipo nao encontrado.\n");
        return;
    }

    for (No *x = pets->ini; x; x = x->prox) {
        if (((Pet *)x->dado)->codigo_tipo == c->where_codigo) {
            printf("  Erro: existem pets deste tipo, nao foi removido.\n");
            return;
        }
    }

    lista_remover(tipos, no);
    printf("  Tipo de pet removido.\n");
}

/* Recebe void* pra bater com o callback da arvore. */
static void mostrar(void *dado)
{
    TipoPet *t = dado;
    printf("  %d | %s\n", t->codigo, t->descricao);
}

/* Sem order by imprime na ordem da lista. Com order by joga os registros
   numa arvore (chave = descricao) e imprime em ordem, sem mexer na lista. */
static void selecionar(Comando *c, Lista *tipos)
{
    NoArvore *raiz = NULL;

    for (No *no = tipos->ini; no; no = no->prox) {
        TipoPet *t = no->dado;
        if (c->tem_where && t->codigo != c->where_codigo) continue;
        if (c->ordenar) raiz = arvore_inserir(raiz, t->descricao, t);
        else            mostrar(t);
    }
    arvore_percorrer(raiz, mostrar);
    arvore_liberar(raiz);
}

/* Unica funcao publica do modulo: despacha pela letra da operacao. */
void tipo_pet_executar(Comando *c, Lista *tipos, Lista *pets)
{
    if      (c->operacao == 'I') inserir(c, tipos);
    else if (c->operacao == 'U') alterar(c, tipos);
    else if (c->operacao == 'D') remover(c, tipos, pets);
    else if (c->operacao == 'S') selecionar(c, tipos);
    else printf("  Erro: operacao desconhecida.\n");

}
