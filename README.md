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
  main.c        -> CLI da aplicação de firewall (escolhe a estrutura via --structure)
  benchmark.c   -> harness de benchmark (gera results.csv)
scripts/
  generate_plots.py -> lê results.csv e gera as Figuras 2, 3 e 4
```

## Interface comum das duas árvores

| Operação | m=4 (`firewall_*`) | Binária (`binary_firewall_*`) |
|---|---|---|
| Inserir | `firewall_tree_insert` | `binary_firewall_tree_insert` |
| Remover | `firewall_tree_remove` | `binary_firewall_tree_remove` |
| Consultar | `firewall_tree_contains` | `binary_firewall_tree_contains` |
| Nº de nós | `firewall_tree_count_nodes` | `binary_firewall_tree_count_nodes` |
| Altura | `firewall_tree_height` | `binary_firewall_tree_height` |
| Memória estimada | `firewall_tree_estimated_memory` | `binary_firewall_tree_estimated_memory` |

## Como compilar

```bash
make
```

Isso gera `build/firewall`.

## Como usar a CLI

```bash
# Consultar uma lista de IPs contra a lista bloqueada (padrão: m=4)
./build/firewall --blocked tests/blocked_ips.txt --check tests/input_ips.txt

# Usar a árvore binária em vez da m=4
./build/firewall --blocked tests/blocked_ips.txt --structure binary --check tests/input_ips.txt

# Inserir um IP na lista bloqueada
./build/firewall --blocked tests/blocked_ips.txt --add 1.2.3.4

# Remover um IP da lista bloqueada
./build/firewall --blocked tests/blocked_ips.txt --remove 1.2.3.4

# Consultar um único IP
./build/firewall --blocked tests/blocked_ips.txt --query 8.8.8.8

# Ver estatísticas estruturais (nós, altura, memória)
./build/firewall --blocked tests/blocked_ips.txt --stats
```

## Como reproduzir os experimentos (Tabela 4 e Figuras 2-4 do artigo)

```bash
make run-benchmark
```

Isso:
1. Compila e roda `build/benchmark`, que gera `results.csv` na raiz do
   projeto com uma linha por combinação de (N, massa de dados, estrutura),
   contendo tempo médio de inserção/busca/remoção (µs/op), número de nós,
   altura e memória estimada (média de 5 execuções por configuração,
   `clock_gettime(CLOCK_MONOTONIC)`).
2. Roda `scripts/generate_plots.py`, que lê o CSV e gera
   `figura2_tempo_busca.png`, `figura3_nos_memoria.png` e
   `figura4_insercao_remocao.png`.

Requisitos para o script de gráficos: `pip install pandas matplotlib`.

### Nota sobre reprodutibilidade

O benchmark usa uma seed fixa (`srand(42)`) para tornar os resultados
reprodutíveis entre execuções na mesma máquina. Os valores absolutos de
tempo variam conforme hardware e carga do sistema; a *forma* dos
resultados (m=4 mais rápida em busca, altura pela metade, etc.) deve se
manter estável entre máquinas.
