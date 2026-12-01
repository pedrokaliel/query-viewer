#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "pessoa.h"
#include "tabela.h"
#include "pet.h"


/* Copia o texto pro campo, mas so se couber inteiro. Com strncpy o valor era
   cortado em silencio ANTES da validacao: "04/10/20022" virava "04/10/2002" e
   passava. Agora valor grande demais e recusado, nao cortado. */
static int copiar(char *dest, size_t tam, const char *valor)
{
    if (strlen(valor) >= tam) return 0;
    strcpy(dest, valor);
    return 1;
}

/* Grava um par campo/valor na struct. Devolve 0 se o campo nao existe (ou, na
   data, se o valor nao cabe no campo). */
static int preencher(Pessoa *p, const char *campo, const char *valor)
{
    if      (strcmp(campo, "codigo") == 0)          p->codigo = atoi(valor);
    else if (strcmp(campo, "nome") == 0)            strncpy(p->nome, valor, sizeof(p->nome) - 1);
    else if (strcmp(campo, "fone") == 0)            strncpy(p->fone, valor, sizeof(p->fone) - 1);
    else if (strcmp(campo, "data_nascimento") == 0) return copiar(p->data_nascimento, sizeof(p->data_nascimento), valor);
    else if (strcmp(campo, "endereco") == 0)        strncpy(p->endereco, valor, sizeof(p->endereco) - 1);
    else return 0;
    return 1;
}

/* divisivel por 4, menos os seculos, a nao ser que divida por 400 */
static int bissexto(int ano)
{
    return (ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0;
}

/* Formato dd/mm/aaaa com exatamente 10 caracteres. Confere se o dia existe
   naquele mes (fevereiro com bissexto), barra data no futuro e idade acima
   de 120 anos. */
static int data_valida(const char *d)
{
    static const int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int dia, mes, ano, n = 0;
    time_t agora = time(NULL);
    struct tm *hoje = localtime(&agora);
    int ano_hoje = hoje->tm_year + 1900;
    /* hoje e a data viram um numero aaaammdd, comparar fica um <= so */
    int ate_hoje = ano_hoje * 10000 + (hoje->tm_mon + 1) * 100 + hoje->tm_mday;

    /* O %d aceita espaco e sinal (" 4/10/2002", "+4/10/2002" tinham 10
       caracteres e passavam), entao antes do sscanf confere caractere por
       caractere: digitos nas posicoes certas e barras no 3o e no 6o. */
    if (strlen(d) != 10) return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) { if (d[i] != '/') return 0; }
        else if (!isdigit((unsigned char)d[i])) return 0;
    }

    sscanf(d, "%d/%d/%d%n", &dia, &mes, &ano, &n);
    if (n != 10 || mes < 1 || mes > 12) return 0;   /* se o sscanf falhou, n e 0 e sai aqui */
    if (ano < ano_hoje - 120) return 0;

    int max = dias[mes - 1];
    if (mes == 2 && bissexto(ano)) max = 29;
    if (dia < 1 || dia > max) return 0;
    return ano * 10000 + mes * 100 + dia <= ate_hoje;
}

/* So letras e espaco, e precisa ter pelo menos uma letra: antes "   " passava
   (o nome nao era vazio e espaco era permitido) e a pessoa ficava sem nome.
   Byte >= 128 e pedaco de letra acentuada em UTF-8, entao conta como letra. */
static int nome_valido(const char *s)
{
    int tem_letra = 0;

    for (; *s; s++) {
        if (isalpha((unsigned char)*s) || (unsigned char)*s >= 128)
            tem_letra = 1;
        else if (*s != ' ')
            return 0;                  /* numero, simbolo, tab... */
    }
    return tem_letra;
}

/* Devolve a mensagem de erro, ou NULL se o registro esta ok. */
static const char *validar(Pessoa *p)
{
    if (p->codigo <= 0 || p->nome[0] == '\0' || p->data_nascimento[0] == '\0')
        return "campos obrigatorios: codigo, nome, data_nascimento";
    if (!nome_valido(p->nome))
        return "nome deve ter apenas letras e espacos (pelo menos uma letra)";
    if (!data_valida(p->data_nascimento))
        return "data_nascimento invalida (dd/mm/aaaa, existente, nao futura, max. 120 anos)";
    return NULL;
}

/* Monta o registro zerado, valida, checa codigo duplicado e so entao insere. */
static void inserir(Comando *c, Lista *pessoas)
{
    Pessoa p = {0};
    const char *erro;

    for (int i = 0; i < c->qtd; i++) {
        if (!preencher(&p, c->campos[i], c->valores[i])) {
            printf("  Erro: campo '%s' nao existe ou o valor e invalido.\n", c->campos[i]);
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

/* Tabela do select. Fica no arquivo (static) porque o mostrar e chamado pela
   arvore e so recebe o registro, nao da pra passar a tabela por parametro. */
static Tabela tab;

/* Transforma uma pessoa nas 5 celulas de texto da tabela. O codigo e int e
   precisa virar string em algum lugar: usa o buffer "cod" que quem chama empresta. */
static void celulas(Pessoa *p, char *cod, const char *cel[])
{
    snprintf(cod, 12, "%d", p->codigo);
    cel[0] = cod;
    cel[1] = p->nome;
    cel[2] = p->fone;
    cel[3] = p->data_nascimento;
    cel[4] = p->endereco;
}

/* Recebe void* pra bater com o callback da arvore. Imprime uma linha da tabela. */
static void mostrar(void *dado)
{
    char cod[12];
    const char *cel[5];

    celulas(dado, cod, cel);
    tab_linha(&tab, cel);
}

/* Select em tabela, com duas passadas pela lista:
   1a) so mede a largura das colunas (tem que ver todas as linhas antes de
       desenhar o cabecalho);
   2a) imprime. Sem order by imprime direto, na ordem da lista. Com order by
       joga os registros numa arvore (chave = nome) e imprime em ordem, sem
       mexer na lista. */
static void selecionar(Comando *c, Lista *pessoas)
{
    static const char *titulos[] = {"Codigo", "Nome", "Fone", "Nascimento", "Endereco"};
    NoArvore *raiz = NULL;
    char cod[12];
    const char *cel[5];
    int achou = 0;

    tab_iniciar(&tab, 5, titulos);
    for (No *no = pessoas->ini; no; no = no->prox) {         /* 1a passada */
        Pessoa *p = no->dado;
        if (c->tem_where && p->codigo != c->where_codigo) continue;
        celulas(p, cod, cel);
        tab_medir(&tab, cel);
        achou++;
    }

    tab_cabecalho(&tab);
    for (No *no = pessoas->ini; no; no = no->prox) {         /* 2a passada */
        Pessoa *p = no->dado;
        if (c->tem_where && p->codigo != c->where_codigo) continue;
        if (c->ordenar) raiz = arvore_inserir(raiz, p->nome, p);
        else            mostrar(p);
    }
    arvore_percorrer(raiz, mostrar);
    arvore_liberar(raiz);
    tab_rodape(&tab, achou);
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
