#include "binary_firewall_tree.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IPV4_BITS 32
#define BINARY_BRANCHING_FACTOR 2

typedef struct BinaryFirewallNode {
    struct BinaryFirewallNode *children[BINARY_BRANCHING_FACTOR];
    bool terminal;
} BinaryFirewallNode;

static void free_node(BinaryFirewallNode *node) {
    if (!node) {
        return;
    }

    for (int i = 0; i < BINARY_BRANCHING_FACTOR; ++i) {
        free_node(node->children[i]);
    }

    free(node);
}

static char *duplicate_string(const char *text) {
    size_t length = strlen(text) + 1;
    char *copy = (char *)malloc(length);

    if (copy != NULL) {
        memcpy(copy, text, length);
    }

    return copy;
}

static char *trim_whitespace(char *text) {
    char *end;

    while (*text != '\0' && isspace((unsigned char)*text)) {
        ++text;
    }

    if (*text == '\0') {
        return text;
    }

    end = text + strlen(text);
    while (end > text && isspace((unsigned char)*(end - 1))) {
        --end;
    }

    *end = '\0';
    return text;
}

static bool parse_ipv4(const char *ip, uint32_t *value) {
    unsigned int octets[4];
    int matched = sscanf(ip, "%u.%u.%u.%u", &octets[0], &octets[1], &octets[2], &octets[3]);

    if (matched != 4) {
        return false;
    }

    for (int i = 0; i < 4; ++i) {
        if (octets[i] > 255U) {
            return false;
        }
    }

    *value = ((uint32_t)octets[0] << 24) |
             ((uint32_t)octets[1] << 16) |
             ((uint32_t)octets[2] << 8) |
             (uint32_t)octets[3];

    return true;
}

static int bit_at(uint32_t value, int depth) {
    return (int)((value >> (31 - depth)) & 1U);
}

static void format_ipv4(uint32_t value, char *buffer, size_t size) {
    snprintf(buffer, size, "%u.%u.%u.%u",
             (unsigned int)((value >> 24) & 0xFFU),
             (unsigned int)((value >> 16) & 0xFFU),
             (unsigned int)((value >> 8) & 0xFFU),
             (unsigned int)(value & 0xFFU));
}

static bool has_children(const BinaryFirewallNode *node) {
    for (int i = 0; i < BINARY_BRANCHING_FACTOR; ++i) {
        if (node->children[i] != NULL) {
            return true;
        }
    }
    return false;
}

static void insert_bits(BinaryFirewallNode *node, uint32_t value, int depth) {
    if (depth == IPV4_BITS) {
        node->terminal = true;
        return;
    }

    int bit = bit_at(value, depth);
    if (node->children[bit] == NULL) {
        node->children[bit] = (BinaryFirewallNode *)calloc(1, sizeof(BinaryFirewallNode));
        if (node->children[bit] == NULL) {
            fprintf(stderr, "Erro ao alocar no da arvore binaria.\n");
            exit(EXIT_FAILURE);
        }
    }

    insert_bits(node->children[bit], value, depth + 1);
}

static bool contains_bits(const BinaryFirewallNode *node, uint32_t value, int depth) {
    if (node == NULL) {
        return false;
    }

    if (depth == IPV4_BITS) {
        return node->terminal;
    }

    return contains_bits(node->children[bit_at(value, depth)], value, depth + 1);
}

static bool remove_bits(BinaryFirewallNode *node, uint32_t value, int depth) {
    if (node == NULL) {
        return false;
    }

    if (depth == IPV4_BITS) {
        if (!node->terminal) {
            return false;
        }

        node->terminal = false;
        return true;
    }

    int bit = bit_at(value, depth);
    if (node->children[bit] == NULL) {
        return false;
    }

    bool removed = remove_bits(node->children[bit], value, depth + 1);
    if (!removed) {
        return false;
    }

    if (!node->children[bit]->terminal && !has_children(node->children[bit])) {
        free_node(node->children[bit]);
        node->children[bit] = NULL;
    }

    return true;
}

static void collect_ips(BinaryFirewallNode *node, uint32_t prefix, int depth, FILE *file) {
    if (node == NULL) {
        return;
    }

    if (depth == IPV4_BITS) {
        if (node->terminal) {
            char buffer[32];
            format_ipv4(prefix, buffer, sizeof(buffer));
            fprintf(file, "%s\n", buffer);
        }
        return;
    }

    for (int bit = 0; bit < BINARY_BRANCHING_FACTOR; ++bit) {
        if (node->children[bit] != NULL) {
            uint32_t next_prefix = prefix | ((uint32_t)bit << (31 - depth));
            collect_ips(node->children[bit], next_prefix, depth + 1, file);
        }
    }
}

static size_t count_nodes(const BinaryFirewallNode *node) {
    if (node == NULL) {
        return 0;
    }

    return 1 +
           count_nodes(node->children[0]) +
           count_nodes(node->children[1]);
}

static int height(const BinaryFirewallNode *node) {
    int left;
    int right;

    if (node == NULL) {
        return 0;
    }

    left = height(node->children[0]);
    right = height(node->children[1]);
    return 1 + (left > right ? left : right);
}

bool binary_firewall_tree_init(BinaryFirewallTree *tree) {
    if (tree == NULL) {
        return false;
    }

    tree->root = (BinaryFirewallNode *)calloc(1, sizeof(BinaryFirewallNode));
    return tree->root != NULL;
}

void binary_firewall_tree_free(BinaryFirewallTree *tree) {
    if (tree == NULL) {
        return;
    }

    free_node(tree->root);
    tree->root = NULL;
}

bool binary_firewall_tree_insert(BinaryFirewallTree *tree, const char *ip) {
    uint32_t value;

    if (tree == NULL || ip == NULL || !parse_ipv4(ip, &value)) {
        return false;
    }

    insert_bits(tree->root, value, 0);
    return true;
}

bool binary_firewall_tree_remove(BinaryFirewallTree *tree, const char *ip) {
    uint32_t value;

    if (tree == NULL || ip == NULL || !parse_ipv4(ip, &value)) {
        return false;
    }

    return remove_bits(tree->root, value, 0);
}

bool binary_firewall_tree_contains(const BinaryFirewallTree *tree, const char *ip) {
    uint32_t value;

    if (tree == NULL || ip == NULL || !parse_ipv4(ip, &value)) {
        return false;
    }

    return contains_bits(tree->root, value, 0);
}

bool binary_firewall_tree_load_from_file(BinaryFirewallTree *tree, const char *path, int *loaded_count) {
    FILE *file;
    char line[64];
    int count = 0;

    if (tree == NULL || path == NULL) {
        return false;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        if (errno == ENOENT) {
            FILE *new_file = fopen(path, "w");
            if (new_file != NULL) {
                fclose(new_file);
            }
            if (loaded_count != NULL) {
                *loaded_count = 0;
            }
            return true;
        }
        return false;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *ip = trim_whitespace(line);
        if (*ip == '\0') {
            continue;
        }

        if (binary_firewall_tree_insert(tree, ip)) {
            ++count;
        }
    }

    fclose(file);

    if (loaded_count != NULL) {
        *loaded_count = count;
    }

    return true;
}

bool binary_firewall_tree_save_to_file(const BinaryFirewallTree *tree, const char *path) {
    FILE *file;

    if (tree == NULL || path == NULL) {
        return false;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return false;
    }

    collect_ips(tree->root, 0, 0, file);
    fclose(file);
    return true;
}

bool binary_firewall_tree_check_file(const BinaryFirewallTree *tree, const char *path) {
    FILE *file;
    char line[64];
    int checked = 0;
    int blocked = 0;

    if (tree == NULL || path == NULL) {
        return false;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *ip = trim_whitespace(line);
        if (*ip == '\0') {
            continue;
        }

        ++checked;
        if (binary_firewall_tree_contains(tree, ip)) {
            ++blocked;
            printf("%s -> BLOCKED\n", ip);
        }
    }

    fclose(file);
    printf("Resumo: %d IPs verificados, %d bloqueados.\n", checked, blocked);
    return true;
}

size_t binary_firewall_tree_count_nodes(const BinaryFirewallTree *tree) {
    if (tree == NULL) {
        return 0;
    }

    return count_nodes(tree->root);
}

int binary_firewall_tree_height(const BinaryFirewallTree *tree) {
    if (tree == NULL) {
        return 0;
    }

    return height(tree->root);
}

size_t binary_firewall_tree_estimated_memory(const BinaryFirewallTree *tree) {
    return binary_firewall_tree_count_nodes(tree) * sizeof(BinaryFirewallNode);
}

bool binary_firewall_db_init(BinaryFirewallDatabase *db, const char *path, int *loaded_count) {
    if (db == NULL || path == NULL) {
        return false;
    }

    memset(db, 0, sizeof(*db));

    if (!binary_firewall_tree_init(&db->tree)) {
        return false;
    }

    db->path = duplicate_string(path);
    if (db->path == NULL) {
        binary_firewall_tree_free(&db->tree);
        return false;
    }

    return binary_firewall_tree_load_from_file(&db->tree, db->path, loaded_count);
}

void binary_firewall_db_free(BinaryFirewallDatabase *db) {
    if (db == NULL) {
        return;
    }

    free(db->path);
    db->path = NULL;
    binary_firewall_tree_free(&db->tree);
}

bool binary_firewall_db_add(BinaryFirewallDatabase *db, const char *ip) {
    if (db == NULL || ip == NULL) {
        return false;
    }

    if (!binary_firewall_tree_insert(&db->tree, ip)) {
        return false;
    }

    return binary_firewall_tree_save_to_file(&db->tree, db->path);
}

bool binary_firewall_db_remove(BinaryFirewallDatabase *db, const char *ip) {
    if (db == NULL || ip == NULL) {
        return false;
    }

    if (!binary_firewall_tree_remove(&db->tree, ip)) {
        return false;
    }

    return binary_firewall_tree_save_to_file(&db->tree, db->path);
}

bool binary_firewall_db_contains(const BinaryFirewallDatabase *db, const char *ip) {
    if (db == NULL || ip == NULL) {
        return false;
    }

    return binary_firewall_tree_contains(&db->tree, ip);
}

bool binary_firewall_db_check_file(const BinaryFirewallDatabase *db, const char *path) {
    if (db == NULL || path == NULL) {
        return false;
    }

    return binary_firewall_tree_check_file(&db->tree, path);
}
