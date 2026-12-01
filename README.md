# mini-sql

Mini gerenciador de pets em C que interpreta comandos no estilo SQL. Trabalho de Estruturas de Dados: lista duplamente encadeada, fila, árvore binária de busca e persistência em arquivo binário.

## O que ele faz

Controla três tabelas relacionadas:

| Tabela | Campos |
|---|---|
| `pessoa` | codigo, nome, fone, data_nascimento (dd/mm/aaaa), endereco |
| `tipo_pet` | codigo, descricao |
| `pet` | codigo, codigo_pes (dono), nome, codigo_tipo |

Os comandos são lidos de um script (arquivo ou digitados), validados, separados em uma fila por tabela e executados na ordem original.

## Comandos aceitos

```
insert into <tabela>(<campo>, ...) values(<valor>, ...);
update <tabela> set <campo> = <valor>[, ...] where codigo = <N>;
delete from <tabela> where codigo = <N>;
select * from <tabela> [where codigo = <N>] [order by nome];
```

- Palavras-chave em minúsculas; tabelas: `pessoa`, `tipo_pet`, `pet`.
- Textos entre aspas simples; vírgulas dentro das aspas são respeitadas.
- `update` e `delete` exigem `where codigo = N`.
- Em `tipo_pet`, `nome` vale como sinônimo de `descricao`; em `pet`, `codigo_cli` vale como `codigo_pes`.

## Regras de integridade

- `codigo` é a chave: único e imutável.
- Pessoa: `codigo`, `nome` e `data_nascimento` são obrigatórios.
- Nome só aceita letras e espaços (acentos ok).
- Data no formato exato `dd/mm/aaaa` (só dígitos e barras), precisa existir (confere dias por mês e ano bissexto), não pode ser futura e a idade máxima é 120 anos.
- Campos `codigo*` só aceitam números (até 9 dígitos).
- Pet: só entra (ou muda de dono/tipo) se a pessoa e o tipo existirem.
- Não remove pessoa que ainda tem pets, nem tipo em uso por algum pet.
- `update` é tudo ou nada: se qualquer campo for inválido, nada muda.

## Estrutura

```
include/   cabeçalhos (.h)
src/       código-fonte (.c)
data/      arquivos .bin gerados pelo programa
scripts/   script.txt com comandos de teste
complila
```

| Módulo | Responsabilidade |
|---|---|
| `lista` | lista duplamente encadeada genérica + leitura/gravação em `.bin` |
| `arvore` | árvore binária usada só para o `order by nome` |
| `comando` | fila de comandos e validação sintática |
| `tabela` | desenha as tabelas do `select` no terminal (ASCII, colunas medidas pelo conteúdo) |
| `pessoa`, `tipo_pet`, `pet` | regras de cada tabela |
| `main` | menu, e para cada script: lê, valida, distribui nas filas e executa; ao sair, salva |

## Como compilar e rodar

Rode o comando 
```
gcc -Wall -Wextra -Iinclude -o [nome] src/*.c
```

Após isso 
```
[nome].exe
```

O programa mostra um menu e volta a ele depois de cada ação, até você escolher `0`:

```
+==========================================+
|            MINI-SQL  -  PETS             |
+==========================================+
|  1 - Ler script de arquivo               |
|  2 - Digitar script                      |
|  3 - Limpar todas as tabelas             |
|  4 - Visualizar tabelas                  |
|  0 - Salvar e sair                       |
+==========================================+
```

- **1** pede o nome do arquivo (ex.: `scripts/script.txt`) e executa os comandos.
- **2** deixa digitar um comando por linha (linha vazia termina).
- **3** apaga todos os registros das três tabelas, depois de pedir confirmação.
- **4** mostra os dados atuais de uma tabela (ou de todas) sem precisar escrever um `select`.
- **0** grava tudo em `data/` e sai. Os dados são recarregados na próxima execução (as opções 1 a 4 só mexem na memória até aqui).

`make clean` apaga o executável e os `.bin`.

Sem `make`: `gcc -Wall -Wextra -Iinclude -o pets src/*.c`

## Exemplo de saída

```
> select * from pet order by nome;
  +--------+---------+----------+--------------+
  | Codigo | Nome    | Dono     | Tipo         |
  +--------+---------+----------+--------------+
  | 1      | bilu    | joao (1) | gato (2)     |
  | 2      | brother | joao (1) | cachorro (1) |
  +--------+---------+----------+--------------+
  2 registro(s)
> delete from pessoa where codigo = 1;
  Erro: a pessoa ainda possui pets, nao foi removida.
```

## Limitações conhecidas

- `)` dentro de um valor no `insert` faz o comando ser rejeitado.
- A validação da data usa o relógio da máquina ("hoje" e o limite de 120 anos).
- Um `select` sem resultado mostra só o cabeçalho e "Nenhum registro encontrado"; `select` aceita só `*` e `order by nome`.
- Na tabela, texto com mais de 30 caracteres é cortado com `...` (o dado guardado não muda).
- As bordas são ASCII de propósito; acentos dependem do terminal estar em UTF-8.
