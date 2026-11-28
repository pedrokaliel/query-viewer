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
| `pessoa`, `tipo_pet`, `pet` | regras de cada tabela |
| `main` | lê o script, valida, distribui nas filas, executa e salva |

## Como compilar e rodar

```
make
./pets
```

No menu escolha `1` e informe `scripts/script.txt`, ou `2` para digitar comandos (linha vazia termina). Os dados são gravados em `data/` ao final e recarregados na próxima execução. `make clean` apaga o executável e os `.bin`.

Sem `make`: `gcc -Wall -Wextra -Iinclude -o pets src/*.c`

## Exemplo de saída

```
> insert into pet(codigo, codigo_pes, nome, codigo_tipo) values(1, 1, 'bilu', 2);
  Pet inserido.
> select * from pet order by nome;
  1 | dono: 1 | bilu | tipo: 2
  2 | dono: 1 | brother | tipo: 1
> delete from pessoa where codigo = 1;
  Erro: a pessoa ainda possui pets, nao foi removida.
```

## Limitações conhecidas

- `)` dentro de um valor no `insert` faz o comando ser rejeitado.
- A data não confere dias por mês nem ano bissexto.
- `select` aceita só `*` e `order by nome`.
