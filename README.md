# ipv4-digital-tree-firewall

Implementação em C de duas estruturas de Árvore Digital — **Árvore Digital
Binária (m = 2)** e **Árvore Digital m-ária (m = 4)** — aplicadas ao
armazenamento e consulta de endereços IPv4 em uma lista de bloqueio de
firewall, com uma interface comum entre as duas estruturas para permitir
comparação direta de desempenho.

Este repositório dá suporte ao artigo *"Comparação entre Árvores Digitais
Binárias e Árvores Digitais m-árias com m = 4 na Consulta de Endereços IPv4
em um Sistema de Firewall"* (UFABC, AED-II).

## O que a aplicação faz

- Mantém uma lista de IPs bloqueados representada como árvore digital
  (binária ou m=4, à escolha).
- Persiste a lista em um arquivo TXT.
- Permite inserir, remover e consultar IPs (`buscar`/`contains`).
- Verifica uma lista de IPs de entrada contra a lista bloqueada, simulando
  um firewall.
- Inclui um **harness de benchmark** que gera três massas de dados
  (aleatória, sequencial, prefixo semelhante) em várias escalas (1.000 a
  100.000 IPs), mede tempo de inserção/busca/remoção, número de nós,
  altura e memória estimada — reproduzindo integralmente a Tabela 4 e as
  Figuras 2-4 do artigo.

## Estrutura do projeto

```
src/
  firewall_tree.h / firewall_tree.c            -> Árvore Digital m-ária (m=4)
  binary_firewall_tree.h / binary_firewall_tree.c -> Árvore Digital Binária (m=2)
  main.c        -> CLI da aplicação de firewall
  benchmark.c   -> harness de benchmark (gera results.csv)
  generate_plots.py -> gera gráficos a partir de results.csv

build/
  firewall      -> binário compilado da CLI

tests/
  blocked_ips.txt
  input_ips.txt
  input100000.txt
  input1M.txt
```

## Como compilar

Use o `Makefile` para compilar a CLI e gerar o benchmark:

```bash
make
```

Isso gera `build/firewall`.

Para compilar o harness de benchmark:

```bash
make benchmark
```

Para testar a CLI rapidamente com um exemplo de consulta:

```bash
make run
```

Para mudar o IP ou a estrutura de teste:

```bash
make run STRUCTURE=binary IP=1.2.3.
```4 MODE=query

Para gerar os gráficos a partir do CSV de benchmark:

```bash
make plots
```

## Como usar a CLI

A CLI atual carrega um arquivo de IPs bloqueados e executa uma das ações.
A seleção da estrutura é feita com `--structure <m4|binary>`.

- `--input <arquivo>` : verifica uma lista de IPs contra a lista bloqueada
- `--add <ip>` : adiciona um IP
- `--remove <ip>` : remove um IP
- `--query <ip>` : consulta um único IP

```bash
# Consultar uma lista de IPs contra a lista bloqueada usando a árvore m=4
./build/firewall --blocked tests/blocked_ips.txt --structure m4 --input tests/input_ips.txt

# Consultar uma lista de IPs usando a árvore binária
./build/firewall --blocked tests/blocked_ips.txt --structure binary --input tests/input_ips.txt

# Inserir um IP na lista bloqueada usando m=4
./build/firewall --blocked tests/blocked_ips.txt --structure m4 --add 1.2.3.4

# Remover um IP da lista bloqueada usando binário
./build/firewall --blocked tests/blocked_ips.txt --structure binary --remove 1.2.3.4

# Consultar um único IP usando m=4
./build/firewall --blocked tests/blocked_ips.txt --structure m4 --query 8.8.8.8
```

Também é possível usar o atalho de modo com `--mode` e `--ip`:

```bash
./build/firewall --blocked tests/blocked_ips.txt --structure binary --mode query --ip 8.8.8.8
```

A saída inclui um pequeno relatório de execução com o tempo gasto e, no
caso de consultas, o resultado `BLOCKED` ou `ALLOWED`.

## Observações

- A implementação principal da CLI suporta agora a seleção de estrutura via `--structure <m4|binary>`.
- O modo de operação pode ser especificado diretamente com `--mode <check|add|remove|query>` e `--ip <ip>`.
- A opção `--stats` não é oferecida na CLI atual.

## Como reproduzir os experimentos

O diretório contém um harness de benchmark em `src/benchmark.c` e o
script de plot em `src/generate_plots.py`. Instale as dependências Python
antes de executar o script de geração de gráficos:

```bash
python3 -m pip install -r requirements.txt
```

Em seguida, execute:

```bash
gcc -O2 -o build/benchmark src/benchmark.c src/firewall_tree.c src/binary_firewall_tree.c
./build/benchmark
python3 src/generate_plots.py
```

### Nota sobre reprodutibilidade

O benchmark usa uma seed fixa (`srand(42)`) para tornar os resultados
reprodutíveis entre execuções na mesma máquina. Os valores absolutos de
tempo variam conforme hardware e carga do sistema; a *forma* dos
resultados deve se manter estável entre máquinas.
