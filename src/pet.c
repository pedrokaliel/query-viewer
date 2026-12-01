#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pet.h"
#include "tabela.h"
#include "pessoa.h"
#include "tipo_pet.h"

/* Grava um par campo/valor na struct. Devolve 0 se o campo nao existe.
   "codigo_cli" e sinonimo de "codigo_pes". */
static int preencher(Pet *p, const char *campo, const char *valor)
{
    if      (strcmp(campo, "codigo") == 0)      p->codigo = atoi(valor);
    else if (strcmp(campo, "codigo_pes") == 0 ||
             strcmp(campo, "codigo_cli") == 0)  p->codigo_pes = atoi(valor);
    else if (strcmp(campo, "codigo_tipo") == 0) p->codigo_tipo = atoi(valor);
    else if (strcmp(campo, "nome") == 0)        strncpy(p->nome, valor, sizeof(p->nome) - 1);
    else return 0;
    return 1;
}

/* Devolve a mensagem de erro, ou NULL se o registro esta ok.
   Alem dos obrigatorios, confere se dono e tipo existem (chaves estrangeiras). */
static const char *validar(Pet *p, Lista *pessoas, Lista *tipos)
{
    if (p->codigo <= 0 || p->codigo_pes <= 0 || p->codigo_tipo <= 0 || p->nome[0] == '\0')
        return "campos obrigatorios: codigo, codigo_pes, nome, codigo_tipo";
    if (lista_buscar(pessoas, p->codigo_pes) == NULL)
        return "codigo_pes nao e de uma pessoa cadastrada";
    if (lista_buscar(tipos, p->codigo_tipo) == NULL)
        return "codigo_tipo nao e de um tipo de pet cadastrado";
    return NULL;
}

/* Monta o registro zerado, valida, checa codigo duplicado e so entao insere. */
static void inserir(Comando *c, Lista *pets, Lista *pessoas, Lista *tipos)
{
    Pet p = {0};
    const char *erro;

    for (int i = 0; i < c->qtd; i++) {
        if (!preencher(&p, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' nao existe.\n", c->campos[i]);
            return;
        }
    }
    erro = validar(&p, pessoas, tipos);
    if (erro == NULL && lista_buscar(pets, p.codigo) != NULL)
        erro = "ja existe pet com esse codigo";
    if (erro != NULL) {
        printf("  Erro: %s.\n", erro);
        return;
    }
    lista_inserir(pets, &p);
    printf("  Pet inserido.\n");
}


/* Altera uma copia e so grava no original se tudo passar (tudo ou nada).
   O codigo e a chave, por isso nao pode ser alterado. */
static void alterar(Comando *c, Lista *pets, Lista *pessoas, Lista *tipos)
{
    No *no = lista_buscar(pets, c->where_codigo);
    Pet novo;
    const char *erro;

    if (no == NULL) {
        printf("  Erro: pet nao encontrado.\n");
        return;
    }
    novo = *(Pet *)no->dado;
    for (int i = 0; i < c->qtd; i++) {
        if (strcmp(c->campos[i], "codigo") == 0 || !preencher(&novo, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' invalido ou nao pode ser alterado.\n", c->campos[i]);
            return;
        }
    }
    erro = validar(&novo, pessoas, tipos);
    if (erro != NULL) {
        printf("  Erro: %s.\n", erro);
        return;
    }
    *(Pet *)no->dado = novo;
    printf("  Pet alterado.\n");
}


/* Pet pode sair livre: nenhum outro registro depende dele. */
static void remover(Comando *c, Lista *pets)
{
    No *no = lista_buscar(pets, c->where_codigo);
    if (no == NULL) {
        printf("  Erro: pet nao encontrado.\n");
        return;
    }
    lista_remover(pets, no);
    printf("  Pet removido.\n");
}

/* O mostrar so recebe o registro (e a assinatura que a arvore exige), nao tem
   como receber as listas nem a tabela por parametro. Entao o selecionar deixa
   tudo isso aqui, guardado, enquanto o select roda. */
static Lista *pessoas_sel, *tipos_sel;
static Tabela tab;

/* Transforma um pet nas 4 celulas da tabela. Dono e tipo viram "nome (codigo)",
   procurados nas listas (tipo um join). buf guarda os textos que nao existem
   prontos na struct: [0] codigo, [1] dono, [2] tipo. "?" se nao achar. */
static void celulas(Pet *p, char buf[][64], const char *cel[])
{
    No *dono = lista_buscar(pessoas_sel, p->codigo_pes);
    No *tipo = lista_buscar(tipos_sel, p->codigo_tipo);

    snprintf(buf[0], 64, "%d", p->codigo);
    snprintf(buf[1], 64, "%s (%d)", dono ? ((Pessoa *)dono->dado)->nome : "?", p->codigo_pes);
    snprintf(buf[2], 64, "%s (%d)", tipo ? ((TipoPet *)tipo->dado)->descricao : "?", p->codigo_tipo);
    cel[0] = buf[0];
    cel[1] = p->nome;
    cel[2] = buf[1];
    cel[3] = buf[2];
}

/* Recebe void* pra bater com o callback da arvore. Imprime uma linha da tabela. */
static void mostrar(void *dado)
{
    char buf[3][64];
    const char *cel[4];

    celulas(dado, buf, cel);
    tab_linha(&tab, cel);
}

/* Mesmo esquema dos outros selects: 1a passada mede as colunas, 2a imprime
   (direto ou pela arvore, se tiver order by nome). */
static void selecionar(Comando *c, Lista *pets, Lista *pessoas, Lista *tipos)
{
    static const char *titulos[] = {"Codigo", "Nome", "Dono", "Tipo"};
    NoArvore *raiz = NULL;
    char buf[3][64];
    const char *cel[4];
    int achou = 0;

    pessoas_sel = pessoas;
    tipos_sel = tipos;

    tab_iniciar(&tab, 4, titulos);
    for (No *no = pets->ini; no; no = no->prox) {            /* 1a passada */
        Pet *p = no->dado;
        if (c->tem_where && p->codigo != c->where_codigo) continue;
        celulas(p, buf, cel);
        tab_medir(&tab, cel);
        achou++;
    }

    tab_cabecalho(&tab);
    for (No *no = pets->ini; no; no = no->prox) {            /* 2a passada */
        Pet *p = no->dado;
        if (c->tem_where && p->codigo != c->where_codigo) continue;
        if (c->ordenar) raiz = arvore_inserir(raiz, p->nome, p);
        else            mostrar(p);
    }
    arvore_percorrer(raiz, mostrar);
    arvore_liberar(raiz);
    tab_rodape(&tab, achou);
}

/* Unica funcao publica do modulo: despacha pela letra da operacao. */
void pet_executar(Comando *c, Lista *pets, Lista *pessoas, Lista *tipos)
{
    if      (c->operacao == 'I') inserir(c, pets, pessoas, tipos);
    else if (c->operacao == 'U') alterar(c, pets, pessoas, tipos);
    else if (c->operacao == 'D') remover(c, pets);
    else if (c->operacao == 'S') selecionar(c, pets, pessoas, tipos);
    else printf("  Erro: operacao desconhecida.\n");
}
