/*
 * benchmark.c
 *
 * Harness de benchmark comparando a Arvore Digital Binaria (m=2) e a
 * Arvore Digital m-aria (m=4) para armazenamento e consulta de enderecos
 * IPv4 em uma lista de bloqueio de firewall.
 *
 * Gera as tres massas de dados descritas no artigo (aleatoria, sequencial
 * e de prefixo semelhante), mede tempo medio de insercao/busca/remocao,
 * quantidade de nos, altura e memoria estimada, e escreve tudo em um CSV
 * (results.csv) com as mesmas colunas da Tabela 4 do artigo.
 *
 * Compilar (a partir da raiz do repositorio, ajustando os caminhos):
 *   gcc -O2 -Wall -Wextra -std=c99 -o build/benchmark \
 *       src/benchmark.c src/firewall_tree.c src/binary_firewall_tree.c
 *
 * Executar:
 *   ./build/benchmark
 *
 * Saida:
 *   results.csv na pasta corrente.
 */

#define _POSIX_C_SOURCE 199309L

#include "firewall_tree.h"
#include "binary_firewall_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

#define NUM_REPEATS 5

typedef enum {
    MASS_RANDOM = 0,
    MASS_SEQUENTIAL,
    MASS_PREFIX_SHARED,
    MASS_COUNT
} MassType;

static const char *mass_name(MassType m) {
    switch (m) {
        case MASS_RANDOM: return "Aleatoria";
        case MASS_SEQUENTIAL: return "Sequencial";
        case MASS_PREFIX_SHARED: return "Prefixo semelhante";
        default: return "?";
    }
}

static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* Gera uma massa de N enderecos IPv4 (como inteiros de 32 bits) de acordo
 * com o tipo solicitado. O array de saida deve ter capacidade >= n. */
static void generate_mass(MassType type, size_t n, uint32_t *out) {
    switch (type) {
        case MASS_RANDOM:
            for (size_t i = 0; i < n; ++i) {
                uint32_t hi = (uint32_t)(rand() & 0xFFFF);
                uint32_t lo = (uint32_t)(rand() & 0xFFFF);
                out[i] = (hi << 16) | lo;
            }
            break;

        case MASS_SEQUENTIAL: {
            uint32_t base = (10U << 24) | (0U << 16) | (0U << 8) | 1U; /* 10.0.0.1 */
            for (size_t i = 0; i < n; ++i) {
                out[i] = base + (uint32_t)i;
            }
            break;
        }

        case MASS_PREFIX_SHARED: {
            /* 10.16.0.0/12: os 12 bits mais significativos sao fixos,
             * os 20 bits restantes sao aleatorios. */
            uint32_t base = (10U << 24) | (16U << 16); /* 10.16.0.0 */
            uint32_t fixed_prefix = base & 0xFFF00000U; /* mantem os 12 bits iniciais */
            for (size_t i = 0; i < n; ++i) {
                uint32_t random_suffix =
                    (((uint32_t)(rand() & 0xFFFF) << 4) | (uint32_t)(rand() & 0xF)) & 0x000FFFFFU;
                out[i] = fixed_prefix | random_suffix;
            }
            break;
        }

        default:
            break;
    }
}

static void ip_to_string(uint32_t value, char *buffer, size_t size) {
    snprintf(buffer, size, "%u.%u.%u.%u",
              (unsigned int)((value >> 24) & 0xFFU),
              (unsigned int)((value >> 16) & 0xFFU),
              (unsigned int)((value >> 8) & 0xFFU),
              (unsigned int)(value & 0xFFU));
}

typedef struct {
    double insert_us;
    double search_us;
    double remove_us;
    size_t nodes;
    int height;
    size_t memory_bytes;
} RunResult;

static RunResult run_binary(const uint32_t *ips, size_t n) {
    BinaryFirewallTree tree;
    char buffer[32];
    RunResult result = {0};

    binary_firewall_tree_init(&tree);

    double t0 = now_seconds();
    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        binary_firewall_tree_insert(&tree, buffer);
    }
    double t1 = now_seconds();

    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        (void)binary_firewall_tree_contains(&tree, buffer);
    }
    double t2 = now_seconds();

    result.nodes = binary_firewall_tree_count_nodes(&tree);
    result.height = binary_firewall_tree_height(&tree);
    result.memory_bytes = binary_firewall_tree_estimated_memory(&tree);

    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        binary_firewall_tree_remove(&tree, buffer);
    }
    double t3 = now_seconds();

    binary_firewall_tree_free(&tree);

    result.insert_us = (t1 - t0) * 1e6 / (double)n;
    result.search_us = (t2 - t1) * 1e6 / (double)n;
    result.remove_us = (t3 - t2) * 1e6 / (double)n;
    return result;
}

static RunResult run_m4(const uint32_t *ips, size_t n) {
    FirewallTree tree;
    char buffer[32];
    RunResult result = {0};

    firewall_tree_init(&tree);

    double t0 = now_seconds();
    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        firewall_tree_insert(&tree, buffer);
    }
    double t1 = now_seconds();

    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        (void)firewall_tree_contains(&tree, buffer);
    }
    double t2 = now_seconds();

    result.nodes = firewall_tree_count_nodes(&tree);
    result.height = firewall_tree_height(&tree);
    result.memory_bytes = firewall_tree_estimated_memory(&tree);

    for (size_t i = 0; i < n; ++i) {
        ip_to_string(ips[i], buffer, sizeof(buffer));
        firewall_tree_remove(&tree, buffer);
    }
    double t3 = now_seconds();

    firewall_tree_free(&tree);

    result.insert_us = (t1 - t0) * 1e6 / (double)n;
    result.search_us = (t2 - t1) * 1e6 / (double)n;
    result.remove_us = (t3 - t2) * 1e6 / (double)n;
    return result;
}

int main(void) {
    const size_t sizes[] = {1000, 10000, 50000, 100000};
    const size_t num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    srand(42); /* semente fixa para reprodutibilidade */

    FILE *csv = fopen("results.csv", "w");
    if (csv == NULL) {
        fprintf(stderr, "Erro ao criar results.csv\n");
        return EXIT_FAILURE;
    }

    fprintf(csv, "N,Massa,Estrutura,Insercao_us,Busca_us,Remocao_us,Nos,Altura,Memoria_KB\n");

    for (size_t s = 0; s < num_sizes; ++s) {
        size_t n = sizes[s];

        for (int m = 0; m < MASS_COUNT; ++m) {
            uint32_t *ips = (uint32_t *)malloc(n * sizeof(uint32_t));
            if (ips == NULL) {
                fprintf(stderr, "Erro de memoria ao gerar massa (N=%zu)\n", n);
                fclose(csv);
                return EXIT_FAILURE;
            }
            generate_mass((MassType)m, n, ips);

            /* Estrutura binaria: media de NUM_REPEATS execucoes */
            {
                double sum_insert = 0, sum_search = 0, sum_remove = 0;
                RunResult last = {0};
                for (int r = 0; r < NUM_REPEATS; ++r) {
                    last = run_binary(ips, n);
                    sum_insert += last.insert_us;
                    sum_search += last.search_us;
                    sum_remove += last.remove_us;
                }
                fprintf(csv, "%zu,%s,Binaria,%.4f,%.4f,%.4f,%zu,%d,%.1f\n",
                        n, mass_name((MassType)m),
                        sum_insert / NUM_REPEATS, sum_search / NUM_REPEATS, sum_remove / NUM_REPEATS,
                        last.nodes, last.height, (double)last.memory_bytes / 1024.0);
                printf("N=%-7zu Massa=%-20s Binaria   OK\n", n, mass_name((MassType)m));
            }

            /* Estrutura m=4: media de NUM_REPEATS execucoes */
            {
                double sum_insert = 0, sum_search = 0, sum_remove = 0;
                RunResult last = {0};
                for (int r = 0; r < NUM_REPEATS; ++r) {
                    last = run_m4(ips, n);
                    sum_insert += last.insert_us;
                    sum_search += last.search_us;
                    sum_remove += last.remove_us;
                }
                fprintf(csv, "%zu,%s,m=4,%.4f,%.4f,%.4f,%zu,%d,%.1f\n",
                        n, mass_name((MassType)m),
                        sum_insert / NUM_REPEATS, sum_search / NUM_REPEATS, sum_remove / NUM_REPEATS,
                        last.nodes, last.height, (double)last.memory_bytes / 1024.0);
                printf("N=%-7zu Massa=%-20s m=4       OK\n", n, mass_name((MassType)m));
            }

            free(ips);
        }
    }

    fclose(csv);
    printf("\nConcluido. Resultados em results.csv\n");
    return EXIT_SUCCESS;
}
