#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lista.h"
#include "comando.h"
#include "pessoa.h"
#include "tipo_pet.h"
#include "pet.h"

#define ARQ_PESSOAS   "data/pessoas.bin"
#define ARQ_TIPOS_PET "data/tipos_pet.bin"
#define ARQ_PETS      "data/pets.bin"

/* Moldura do menu. So ASCII (+ = |) pra aparecer certo em qualquer terminal.
   Sao 42 caracteres entre as barras, e toda linha do menu tem que ter esse
   mesmo tamanho pra moldura nao entortar. */
#define MOLDURA "+==========================================+\n"

/* Desenha o menu. O que cada opcao faz esta no loop do main. */
static void mostrar_menu(void)
{
    printf("\n" MOLDURA);
    printf("|            MINI-SQL  -  PETS             |\n");
    printf(MOLDURA);
    printf("|  1 - Ler script de arquivo               |\n");
    printf("|  2 - Digitar script                      |\n");
    printf("|  3 - Limpar todas as tabelas             |\n");
    printf("|  4 - Visualizar tabelas                  |\n");
    printf("|  0 - Salvar e sair                       |\n");
    printf(MOLDURA);
    printf("Escolha: ");
}

/* Le uma linha e converte em numero. Usa fgets em vez de scanf pra nao travar
   quando digitam letra: devolve -1 se nao for numero (o main mostra "opcao
   invalida") e 0 se a entrada acabou (tratado como "sair"). */
static int ler_opcao(void)
{
    char buf[32], *fim;
    long v;

    if (fgets(buf, sizeof(buf), stdin) == NULL) return 0;
    v = strtol(buf, &fim, 10);
    if (fim == buf) return -1;          /* nao leu nenhum digito */
    return (int)v;
}

/* Le os comandos (de arquivo ou do teclado) e enfileira um por linha.
   Nao valida nada aqui, so coleta. "ordem" guarda a posicao no script.
   modo 1 = arquivo, 2 = teclado (a escolha ja foi feita no menu). */
static void ler_script(Fila *fila, int modo)
{
    char linha[TAM_DESC], nome_arquivo[100];
    int ordem = 0;
    FILE *entrada = stdin;

    if (modo == 1) {
        printf("Nome do arquivo: ");
        fgets(nome_arquivo, sizeof(nome_arquivo), stdin);
        nome_arquivo[strcspn(nome_arquivo, "\r\n")] = '\0';
        entrada = fopen(nome_arquivo, "r");
        if (entrada == NULL) {
            printf("Nao foi possivel abrir '%s'.\n", nome_arquivo);
            return;
        }
    } else {
        printf("Digite um comando por linha (linha vazia termina):\n");
    }

    while (fgets(linha, sizeof(linha), entrada)) {  /* no teclado, linha vazia encerra; no arquivo, so ignora */
        Comando c = {0};
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') {
            if (entrada == stdin) break;
            continue;
        }
        c.ordem = ordem++;
        strcpy(c.descricao, linha);
        fila_enfileirar(fila, &c);
    }
    if (entrada != stdin) fclose(entrada);
}

/* Esvazia a fila geral: descarta os invalidos e manda cada valido
   pra fila da sua tabela. */
static void separar_comandos(Fila *fila, Fila *f_pessoa, Fila *f_tipo, Fila *f_pet)
{
    Comando c;

    while (fila_desenfileirar(fila, &c)) {
        if (!validar_comando(&c))
            printf("Comando invalido (descartado): %s\n", c.descricao);
        else if (strcmp(c.tabela, "pessoa") == 0)
            fila_enfileirar(f_pessoa, &c);
        else if (strcmp(c.tabela, "tipo_pet") == 0)
            fila_enfileirar(f_tipo, &c);
        else
            fila_enfileirar(f_pet, &c);
    }
}

/* Devolve a fila cujo primeiro comando tem a menor "ordem". Como cada
   fila ja esta em ordem, comparar as tres frentes basta pra executar tudo
   na sequencia original do script (tipo um merge). */
static Fila *proxima_fila(Fila *f_pessoa, Fila *f_tipo, Fila *f_pet)
{
    Fila *filas[3] = {f_pessoa, f_tipo, f_pet};
    Fila *escolhida = NULL;

    for (int i = 0; i < 3; i++) {
        if (filas[i]->ini == NULL) continue;
        if (escolhida == NULL || filas[i]->ini->cmd.ordem < escolhida->ini->cmd.ordem)
            escolhida = filas[i];
    }
    return escolhida;
}

/* Executa o que sobrou nas tres filas, sempre pegando o comando mais antigo
   (proxima_fila) e entregando pro modulo da tabela dele. Era o "passo 3" do
   main, separado pra poder rodar de novo a cada script do menu. */
static void executar_filas(Fila *f_pessoa, Fila *f_tipo, Fila *f_pet,
                           Lista *pessoas, Lista *tipos, Lista *pets)
{
    Fila *proxima;
    Comando c;

    while ((proxima = proxima_fila(f_pessoa, f_tipo, f_pet)) != NULL) {
        fila_desenfileirar(proxima, &c);
        printf("> %s\n", c.descricao);

        if (strcmp(c.tabela, "pessoa") == 0)
            pessoa_executar(&c, pessoas, pets);
        else if (strcmp(c.tabela, "tipo_pet") == 0)
            tipo_pet_executar(&c, tipos, pets);
        else
            pet_executar(&c, pets, pessoas, tipos);
    }
}

/* Opcao 3: esvazia as tres listas. Pergunta antes porque nao tem volta. Os
   arquivos .bin so mudam quando salvar e sair (opcao 0), igual a qualquer
   outra alteracao. A lista continua valida depois do lista_liberar (fica
   vazia, com o mesmo tamanho de registro), entao da pra inserir de novo. */
static void limpar_tabelas(Lista *pessoas, Lista *tipos, Lista *pets)
{
    char resp[8];

    printf("Isso apaga TODOS os registros de pessoa, tipo_pet e pet. Confirma? (s/n): ");
    if (fgets(resp, sizeof(resp), stdin) == NULL || (resp[0] != 's' && resp[0] != 'S')) {
        printf("Nada foi apagado.\n");
        return;
    }
    lista_liberar(pessoas);
    lista_liberar(tipos);
    lista_liberar(pets);
    printf("Tabelas limpas. Os arquivos so sao atualizados ao salvar e sair (opcao 0).\n");
}

/* Opcao 4: mostra o que esta carregado agora, sem escrever script. Monta um
   "select *" de mentira (Comando zerado: sem where, sem order by) e entrega
   pro modulo da tabela, que ja sabe desenhar a propria tabela. */
static void visualizar_tabelas(Lista *pessoas, Lista *tipos, Lista *pets)
{
    Comando c = {0};
    int op;

    printf("Qual tabela?\n  1 - pessoa\n  2 - tipo_pet\n  3 - pet\n  4 - todas\nEscolha: ");
    op = ler_opcao();
    if (op < 1 || op > 4) {
        printf("Opcao invalida.\n");
        return;
    }

    c.operacao = 'S';
    if (op == 1 || op == 4) { printf("\n[pessoa]\n");   pessoa_executar(&c, pessoas, pets); }
    if (op == 2 || op == 4) { printf("\n[tipo_pet]\n"); tipo_pet_executar(&c, tipos, pets); }
    if (op == 3 || op == 4) { printf("\n[pet]\n");      pet_executar(&c, pets, pessoas, tipos); }
}

/* O programa em 3 etapas: carrega as listas, mostra o menu ate escolher
   sair (cada script lido passa por ler -> validar/separar -> executar) e
   grava tudo de volta nos arquivos. */
int main(void)
{
    Lista pessoas, tipos, pets;
    Fila fila = {0}, fila_pessoa = {0}, fila_tipo = {0}, fila_pet = {0};
    int opcao;

    /* 1. monta as listas a partir dos arquivos */
    lista_carregar(&pessoas, ARQ_PESSOAS, sizeof(Pessoa));
    lista_carregar(&tipos, ARQ_TIPOS_PET, sizeof(TipoPet));
    lista_carregar(&pets, ARQ_PETS, sizeof(Pet));

    /* 2. menu: repete ate escolher 0. As filas sempre terminam vazias no fim
          de cada script, entao as mesmas variaveis servem pra proxima rodada */
    do {
        mostrar_menu();
        opcao = ler_opcao();

        if (opcao == 1 || opcao == 2) {
            ler_script(&fila, opcao);
            separar_comandos(&fila, &fila_pessoa, &fila_tipo, &fila_pet);
            executar_filas(&fila_pessoa, &fila_tipo, &fila_pet, &pessoas, &tipos, &pets);
        } else if (opcao == 3) {
            limpar_tabelas(&pessoas, &tipos, &pets);
        } else if (opcao == 4) {
            visualizar_tabelas(&pessoas, &tipos, &pets);
        } else if (opcao != 0) {
            printf("Opcao invalida.\n");
        }
    } while (opcao != 0);

    /* 3. grava as listas nos arquivos */
    lista_salvar(&pessoas, ARQ_PESSOAS);
    lista_salvar(&tipos, ARQ_TIPOS_PET);
    lista_salvar(&pets, ARQ_PETS);

    /* ja esta tudo no disco, entao da pra devolver a memoria das listas */
    lista_liberar(&pessoas);
    lista_liberar(&tipos);
    lista_liberar(&pets);
    printf("\nDados salvos.\n");

    printf("Pressione Enter para sair...");
    getchar();
    return 0;
}
