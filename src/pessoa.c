#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pessoa.h"
#include "pet.h"


/* Grava um par campo/valor na struct. Devolve 0 se o campo nao existe. */
static int preencher(Pessoa *p, const char *campo, const char *valor)
{
    if      (strcmp(campo, "codigo") == 0)          p->codigo = atoi(valor);
    else if (strcmp(campo, "nome") == 0)            strncpy(p->nome, valor, sizeof(p->nome) - 1);
    else if (strcmp(campo, "fone") == 0)            strncpy(p->fone, valor, sizeof(p->fone) - 1);
    else if (strcmp(campo, "data_nascimento") == 0) strncpy(p->data_nascimento, valor, sizeof(p->data_nascimento) - 1);
    else if (strcmp(campo, "endereco") == 0)        strncpy(p->endereco, valor, sizeof(p->endereco) - 1);
    else return 0;
    return 1;
}

/* Formato dd/mm/aaaa com exatamente 10 caracteres. Nao confere dia por mes
   nem ano bissexto (31/02 passa). */
static int data_valida(const char *d)
{
    int dia, mes, ano, n = 0;
    sscanf(d, "%d/%d/%d%n", &dia, &mes, &ano, &n);
    return n == 10 && dia >= 1 && dia <= 31 && mes >= 1 && mes <= 12 && ano >= 1900;
}

/* Devolve a mensagem de erro, ou NULL se o registro esta ok. */
static const char *validar(Pessoa *p)
{
    if (p->codigo <= 0 || p->nome[0] == '\0' || p->data_nascimento[0] == '\0')
        return "campos obrigatorios: codigo, nome, data_nascimento";
    if (!data_valida(p->data_nascimento))
        return "data_nascimento deve ser dd/mm/aaaa";
    return NULL;
}

/* Monta o registro zerado, valida, checa codigo duplicado e so entao insere. */
static void inserir(Comando *c, Lista *pessoas)
{
    Pessoa p = {0};
    const char *erro;

    for (int i = 0; i < c->qtd; i++) {
        if (!preencher(&p, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' nao existe.\n", c->campos[i]);
            return;
        }
    }
    erro = validar(&p);
    if (erro == NULL && lista_buscar(pessoas, p.codigo) != NULL)
        erro = "ja existe pessoa com esse codigo";
    if (erro != NULL) {
        printf("  Erro: %s.\n", erro);
        return;
    }
    lista_inserir(pessoas, &p);
    printf("  Pessoa inserida.\n");
}

/* Altera uma copia e so grava no original se tudo passar (tudo ou nada).
   O codigo e a chave, por isso nao pode ser alterado. */
static void alterar(Comando *c, Lista *pessoas)
{
    No *no = lista_buscar(pessoas, c->where_codigo);
    Pessoa novo;
    const char *erro;

    if (no == NULL) {
        printf("  Erro: pessoa nao encontrada.\n");
        return;
    }
    novo = *(Pessoa *)no->dado;              /* altera uma copia e so grava se estiver tudo ok */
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
    *(Pessoa *)no->dado = novo;
    printf("  Pessoa alterada.\n");
}

/* Bloqueia a remocao se algum pet ainda aponta pra essa pessoa. */
static void remover(Comando *c, Lista *pessoas, Lista *pets)
{
    No *no = lista_buscar(pessoas, c->where_codigo);
    if (no == NULL) {
        printf("  Erro: pessoa nao encontrada.\n");
        return;
    }
    for (No *x = pets->ini; x; x = x->prox) {
        if (((Pet *)x->dado)->codigo_pes == c->where_codigo) {
            printf("  Erro: a pessoa ainda possui pets, nao foi removida.\n");
            return;
        }
    }
    lista_remover(pessoas, no);
    printf("  Pessoa removida.\n");
}

/* Recebe void* pra bater com o callback da arvore. */
static void mostrar(void *dado)
{
    Pessoa *p = dado;
    printf("  %d | %s | %s | %s | %s\n", p->codigo, p->nome, p->fone, p->data_nascimento, p->endereco);
}



/* Sem order by imprime na ordem da lista. Com order by joga os registros
   numa arvore (chave = nome) e imprime em ordem, sem mexer na lista. */
static void selecionar(Comando *c, Lista *pessoas)
{
    NoArvore *raiz = NULL;

    for (No *no = pessoas->ini; no; no = no->prox) {
        Pessoa *p = no->dado;
        if (c->tem_where && p->codigo != c->where_codigo) continue;
        if (c->ordenar) raiz = arvore_inserir(raiz, p->nome, p);   /* a arvore ordena */
        else            mostrar(p);
    }
    arvore_percorrer(raiz, mostrar);
    arvore_liberar(raiz);
}

/* Unica funcao publica do modulo: despacha pela letra da operacao. */
void pessoa_executar(Comando *c, Lista *pessoas, Lista *pets)
{
    if      (c->operacao == 'I') inserir(c, pessoas);
    else if (c->operacao == 'U') alterar(c, pessoas);
    else if (c->operacao == 'D') remover(c, pessoas, pets);
    else if (c->operacao == 'S') selecionar(c, pessoas);
    else printf("  Erro: operacao desconhecida.\n");
}
