#ifndef BINARY_FIREWALL_TREE_H
#define BINARY_FIREWALL_TREE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct BinaryFirewallNode BinaryFirewallNode;

typedef struct {
    BinaryFirewallNode *root;
} BinaryFirewallTree;

typedef struct {
    BinaryFirewallTree tree;
    char *path;
} BinaryFirewallDatabase;

bool binary_firewall_tree_init(BinaryFirewallTree *tree);
void binary_firewall_tree_free(BinaryFirewallTree *tree);

bool binary_firewall_tree_insert(BinaryFirewallTree *tree, const char *ip);
bool binary_firewall_tree_remove(BinaryFirewallTree *tree, const char *ip);
bool binary_firewall_tree_contains(const BinaryFirewallTree *tree, const char *ip);

bool binary_firewall_tree_load_from_file(BinaryFirewallTree *tree, const char *path, int *loaded_count);
bool binary_firewall_tree_save_to_file(const BinaryFirewallTree *tree, const char *path);
bool binary_firewall_tree_check_file(const BinaryFirewallTree *tree, const char *path);

size_t binary_firewall_tree_count_nodes(const BinaryFirewallTree *tree);
int binary_firewall_tree_height(const BinaryFirewallTree *tree);
size_t binary_firewall_tree_estimated_memory(const BinaryFirewallTree *tree);

bool binary_firewall_db_init(BinaryFirewallDatabase *db, const char *path, int *loaded_count);
void binary_firewall_db_free(BinaryFirewallDatabase *db);
bool binary_firewall_db_add(BinaryFirewallDatabase *db, const char *ip);
bool binary_firewall_db_remove(BinaryFirewallDatabase *db, const char *ip);
bool binary_firewall_db_contains(const BinaryFirewallDatabase *db, const char *ip);
bool binary_firewall_db_check_file(const BinaryFirewallDatabase *db, const char *path);

#endif
