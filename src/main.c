#include "binary_firewall_tree.h"
#include "firewall_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum {
    STRUCTURE_M4,
    STRUCTURE_BINARY
} StructureType;

typedef enum {
    ACTION_NONE,
    ACTION_ADD,
    ACTION_REMOVE,
    ACTION_QUERY,
    ACTION_CHECK_FILE
} ActionType;

typedef struct {
    StructureType type;
    union {
        FirewallDatabase m4;
        BinaryFirewallDatabase binary;
    } db;
} DatabaseHandle;

static void print_usage(const char *program) {
    printf("Uso:\n");
    printf("  %s --blocked <arquivo> --structure <m4|binary> --input <arquivo>\n", program);
    printf("  %s --blocked <arquivo> --structure <m4|binary> --add <ip>\n", program);
    printf("  %s --blocked <arquivo> --structure <m4|binary> --remove <ip>\n", program);
    printf("  %s --blocked <arquivo> --structure <m4|binary> --query <ip>\n", program);
    printf("Opções alternativas:\n");
    printf("  --mode <check|add|remove|query> --ip <ip>\n");
    printf("  --help ou -h\n");
}

static bool database_init(DatabaseHandle *handle, StructureType type, const char *path, int *loaded_count) {
    if (handle == NULL || path == NULL) {
        return false;
    }

    handle->type = type;
    if (type == STRUCTURE_BINARY) {
        return binary_firewall_db_init(&handle->db.binary, path, loaded_count);
    }

    return firewall_db_init(&handle->db.m4, path, loaded_count);
}

static void database_free(DatabaseHandle *handle) {
    if (handle == NULL) {
        return;
    }

    if (handle->type == STRUCTURE_BINARY) {
        binary_firewall_db_free(&handle->db.binary);
    } else {
        firewall_db_free(&handle->db.m4);
    }
}

static bool database_add(DatabaseHandle *handle, const char *ip) {
    if (handle == NULL || ip == NULL) {
        return false;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_db_add(&handle->db.binary, ip);
    }

    return firewall_db_add(&handle->db.m4, ip);
}

static bool database_remove(DatabaseHandle *handle, const char *ip) {
    if (handle == NULL || ip == NULL) {
        return false;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_db_remove(&handle->db.binary, ip);
    }

    return firewall_db_remove(&handle->db.m4, ip);
}

static bool database_contains(const DatabaseHandle *handle, const char *ip) {
    if (handle == NULL || ip == NULL) {
        return false;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_db_contains(&handle->db.binary, ip);
    }

    return firewall_db_contains(&handle->db.m4, ip);
}

static bool database_check_file(const DatabaseHandle *handle, const char *path) {
    if (handle == NULL || path == NULL) {
        return false;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_db_check_file(&handle->db.binary, path);
    }

    return firewall_db_check_file(&handle->db.m4, path);
}

static size_t database_node_count(const DatabaseHandle *handle) {
    if (handle == NULL) {
        return 0;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_tree_count_nodes(&handle->db.binary.tree);
    }

    return firewall_tree_count_nodes(&handle->db.m4.tree);
}

static int database_height(const DatabaseHandle *handle) {
    if (handle == NULL) {
        return 0;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_tree_height(&handle->db.binary.tree);
    }

    return firewall_tree_height(&handle->db.m4.tree);
}

static size_t database_memory(const DatabaseHandle *handle) {
    if (handle == NULL) {
        return 0;
    }

    if (handle->type == STRUCTURE_BINARY) {
        return binary_firewall_tree_estimated_memory(&handle->db.binary.tree);
    }

    return firewall_tree_estimated_memory(&handle->db.m4.tree);
}

int main(int argc, char **argv) {
    const char *blocked_path = NULL;
    const char *input_path = NULL;
    const char *ip_value = NULL;
    const char *structure_name = "m4";
    const char *mode_name = NULL;
    StructureType structure = STRUCTURE_M4;
    ActionType action = ACTION_NONE;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--blocked") == 0 && i + 1 < argc) {
            blocked_path = argv[++i];
        } else if (strcmp(argv[i], "--structure") == 0 && i + 1 < argc) {
            structure_name = argv[++i];
            if (strcmp(structure_name, "binary") == 0) {
                structure = STRUCTURE_BINARY;
            } else if (strcmp(structure_name, "m4") == 0 || strcmp(structure_name, "4") == 0) {
                structure = STRUCTURE_M4;
            } else {
                fprintf(stderr, "Estrutura inválida: %s\n", structure_name);
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
        } else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            input_path = argv[++i];
            action = ACTION_CHECK_FILE;
        } else if (strcmp(argv[i], "--add") == 0 && i + 1 < argc) {
            ip_value = argv[++i];
            action = ACTION_ADD;
        } else if (strcmp(argv[i], "--remove") == 0 && i + 1 < argc) {
            ip_value = argv[++i];
            action = ACTION_REMOVE;
        } else if (strcmp(argv[i], "--query") == 0 && i + 1 < argc) {
            ip_value = argv[++i];
            action = ACTION_QUERY;
        } else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            mode_name = argv[++i];
            if (strcmp(mode_name, "check") == 0) {
                action = ACTION_CHECK_FILE;
            } else if (strcmp(mode_name, "add") == 0) {
                action = ACTION_ADD;
            } else if (strcmp(mode_name, "remove") == 0) {
                action = ACTION_REMOVE;
            } else if (strcmp(mode_name, "query") == 0) {
                action = ACTION_QUERY;
            } else {
                fprintf(stderr, "Modo inválido: %s\n", mode_name);
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
        } else if (strcmp(argv[i], "--ip") == 0 && i + 1 < argc) {
            ip_value = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else {
            fprintf(stderr, "Argumento inválido: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (blocked_path == NULL) {
        fprintf(stderr, "Informe o caminho do arquivo de IPs bloqueados com --blocked.\n");
        return EXIT_FAILURE;
    }

    if (action == ACTION_NONE) {
        fprintf(stderr, "Informe a operação a ser executada (add/remove/query/input ou --mode).\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (action == ACTION_CHECK_FILE && input_path == NULL) {
        fprintf(stderr, "Informe um arquivo de entrada com --input para o modo check.\n");
        return EXIT_FAILURE;
    }

    if ((action == ACTION_ADD || action == ACTION_REMOVE || action == ACTION_QUERY) && ip_value == NULL) {
        fprintf(stderr, "Informe um IP com --add/--remove/--query ou --ip para o modo especificado.\n");
        return EXIT_FAILURE;
    }

    DatabaseHandle db;
    int loaded_count = 0;
    if (!database_init(&db, structure, blocked_path, &loaded_count)) {
        fprintf(stderr, "Falha ao inicializar o banco interno de IPs bloqueados.\n");
        return EXIT_FAILURE;
    }

    printf("Estrutura selecionada: %s\n", structure == STRUCTURE_BINARY ? "binary" : "m4");
    printf("Banco de IPs carregado: %s (%d IPs).\n", blocked_path, loaded_count);

    clock_t start = clock();
    bool success = true;
    bool found = false;

    switch (action) {
        case ACTION_ADD:
            success = database_add(&db, ip_value);
            if (success) {
                printf("IP %s inserido com sucesso.\n", ip_value);
            }
            break;

        case ACTION_REMOVE:
            success = database_remove(&db, ip_value);
            if (success) {
                printf("IP %s removido com sucesso.\n", ip_value);
            }
            break;

        case ACTION_QUERY:
            found = database_contains(&db, ip_value);
            printf("%s -> %s\n", ip_value, found ? "BLOCKED" : "ALLOWED");
            break;

        case ACTION_CHECK_FILE:
            success = database_check_file(&db, input_path);
            break;

        default:
            break;
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;

    if (!success && action != ACTION_QUERY) {
        fprintf(stderr, "Operação falhou.\n");
        database_free(&db);
        return EXIT_FAILURE;
    }

    printf("Tempo de execução: %.6f segundos\n", elapsed);
    printf("Estrutura: %s\n", structure == STRUCTURE_BINARY ? "Árvore Digital Binária (m=2)" : "Árvore Digital m-ária (m=4)");
    printf("Nós na árvore: %zu\n", database_node_count(&db));
    printf("Altura da árvore: %d\n", database_height(&db));
    printf("Memória estimada: %zu bytes\n", database_memory(&db));

    database_free(&db);
    return EXIT_SUCCESS;
}
